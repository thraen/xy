#define FUSE_USE_VERSION 34

#include <fuse3/fuse_lowlevel.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <assert.h>

#include <pthread.h>
#include "universe.h"

int n_tings_ = 0;
Ting *tings_;

#include <stdatomic.h>
atomic_int fuckoff_ = 0;

/// mostly copied from libfuse examples  hello2
/// we have to implement our own main loop, hence we have to use the low level
/// fuse lib.
///  https://libfuse.github.io/doxygen/include_2fuse__lowlevel_8h.html
/// it's restricted to one single thread for fuse multi threads 
///  see
// https://github.com/libfuse/libfuse/blob/master/lib/fuse_loop_mt.c
/// 

// max 9 significant digits + max 3 digits exponent
// + 2 minus (mantissa+exp) + 1 for 'e')
// + good measure
#define FLOAT_POS_EXP_FORMAT_LEN 80 // 20 *4

static
int fill_stat(fuse_ino_t ino, struct stat *stbuf)
{
    dbg("fill_stat(ino = %lu   )\n", ino);
    stbuf->st_ino = ino;
    if (ino == 1) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    }
    else if (ino > 1) {
        stbuf->st_mode = S_IFREG | 0444;
        stbuf->st_nlink = 1;
        stbuf->st_size = FLOAT_POS_EXP_FORMAT_LEN;
    }
    else  // if ino < 1
        return -1;
    return 0;
}

static
void _getattr(fuse_req_t req, fuse_ino_t ino, struct fuse_file_info *fi)
{
    struct stat stbuf;
    (void) fi;
    memset(&stbuf, 0, sizeof(stbuf));
    if (fill_stat(ino, &stbuf) == -1)
        fuse_reply_err(req, ENOENT);
    else
        fuse_reply_attr(req, &stbuf, 1.0);
}

static
void _lookup(fuse_req_t req, fuse_ino_t parent, const char *name)
{
    int no = atoi(name);

    dbg("_lookup(   %s ) -> no %d\n", name, no);
    if (parent != 1 || no >= n_tings_ || no < 0)
        fuse_reply_err(req, ENOENT);
    else {
        struct fuse_entry_param e = {
            .ino = no+2,
            .generation = 0, // only used when exported over NFS
            .attr_timeout = 1.0,
            .entry_timeout = 1.0
        };
        fill_stat(e.ino, &e.attr);

        fuse_reply_entry(req, &e);
    }
}

struct dirbuf {
        char *p;
        size_t size;
};

static
void dirbuf_add(fuse_req_t req, struct dirbuf *b, const char *name,
                fuse_ino_t ino)
{
    dbg("dirbuf_add %s\n", name);
    struct stat stbuf;
    size_t oldsize = b->size;
    b->size += fuse_add_direntry(req, NULL, 0, name, NULL, 0);
    b->p = (char *) realloc(b->p, b->size);
    memset(&stbuf, 0, sizeof(stbuf));
    stbuf.st_ino = ino;
    fuse_add_direntry(req, b->p + oldsize, b->size - oldsize, name, &stbuf,
                      b->size);
}

#define min(x, y) ((x) < (y) ? (x) : (y))
static
int reply_buf_limited( fuse_req_t req, const char *buf, size_t bufsze,
                       off_t off, size_t maxsize )
{
    if (off < bufsze)
        return fuse_reply_buf(req, buf + off, min(bufsze - off, maxsize));
    else
        return fuse_reply_buf(req, NULL, 0);
}

static
void _readdir( fuse_req_t req, fuse_ino_t ino, size_t size, off_t off,
               struct fuse_file_info *fi )
{
    assert(n_tings_ > 0);
    dbg("_readdir\n");
    (void) fi;
    if (ino != 1)
        fuse_reply_err(req, ENOTDIR);
    else {
        struct dirbuf b;
        memset(&b, 0, sizeof(b));
        dirbuf_add(req, &b, ".", 1);
        dirbuf_add(req, &b, "..", 1);

        char buf[20];
        for (int i=0; i<n_tings_; i++)  {
            snprintf(buf, 20, "%d", i);
            dirbuf_add(req, &b, buf, 2);
        }

        reply_buf_limited(req, b.p, b.size, off, size);
        free(b.p);
    }
}
 
static
void _open( fuse_req_t req, fuse_ino_t ino,
            struct fuse_file_info *fi )
{
    dbg("_open(  %lu)\n", ino);
    if (ino == 1)
        fuse_reply_err(req, EISDIR);
    else if ((fi->flags & O_ACCMODE) != O_RDONLY)
        fuse_reply_err(req, EACCES);
    else
        fuse_reply_open(req, fi);
}

static
void _read( fuse_req_t req, fuse_ino_t ino, size_t size, off_t off,
            struct fuse_file_info *fi )
{
    dbg("_read( size %lu ) -> ting no %lu\n", size, ino-2);
    (void) fi;
    char buf[FLOAT_POS_EXP_FORMAT_LEN];

    vec3 *p = &tings_[ino-2].pos;
//     size_t sze = snprintf(buf, FLOAT_POS_EXP_FORMAT_LEN, "%e  %e  %e", *p[0], *p[1], *p[2]);
    /// fuck can't use %f.
    size_t sze = snprintf(buf, FLOAT_POS_EXP_FORMAT_LEN, "% 10.5f % 10.5f % 10.5f", (*p)[0], (*p)[1], (*p)[2]);

    reply_buf_limited(req, buf, sze, off, size);
}

static
const struct fuse_lowlevel_ops fuse_ops_ = {
        .lookup         = _lookup,
        .getattr        = _getattr,
        .readdir        = _readdir,
        .open           = _open,
        .read           = _read,
};

//// fuck move this to universe
void universe_spin() {
    while (!fuckoff_) {
        evolve();
        usleep(10000);
    }
}

/// actually we don't need our own implementation of that
int my_fuse_session_loop(struct fuse_session *se)
{
	int res = 0;
	struct fuse_buf fbuf = {
		.mem = NULL,
	};

	while (!fuse_session_exited(se)) {
		res = fuse_session_receive_buf(se, &fbuf);

		if (res == -EINTR)
			continue;
		if (res <= 0)
			break;

		fuse_session_process_buf(se, &fbuf);
	}

	free(fbuf.mem);
	if(res > 0)
		/* No error, just the length of the most recently read request */
		res = 0;

	fuse_session_reset(se);

    fuckoff_ = 1;
	return res;
}

int main(int argc, char *argv[])
{
    init_universe();
    get_tings(&n_tings_, &tings_);

    struct fuse_args args = FUSE_ARGS_INIT(argc, argv);
    struct fuse_session *se;
    struct fuse_cmdline_opts opts;
    struct fuse_loop_config config;
    int ret = -1;
    if (fuse_parse_cmdline(&args, &opts) != 0)
        return 1;
    if (opts.show_help) {
        printf("usage: %s [options] <mountpoint>\n\n", argv[0]);
        fuse_cmdline_help();
        fuse_lowlevel_help();
        ret = 0;
        goto err_out1;
    } else if (opts.show_version) {
        printf("FUSE library version %s\n", fuse_pkgversion());
        fuse_lowlevel_version();
        ret = 0;
        goto err_out1;
    }
    if(opts.mountpoint == NULL) {
        printf("usage: %s [options] <mountpoint>\n", argv[0]);
        printf("       %s --help\n", argv[0]);
        ret = 1;
        goto err_out1;
    }
    se = fuse_session_new(&args, &fuse_ops_, sizeof(fuse_ops_), NULL);
    if (se == NULL)
        goto err_out1;
    if (fuse_set_signal_handlers(se) != 0)
        goto err_out2;
    if (fuse_session_mount(se, opts.mountpoint) != 0)
        goto err_out3;

    pthread_t universe_thread;
    pthread_create(&universe_thread, NULL, (void *) universe_spin, NULL);

    fuse_daemonize(opts.foreground);

    ret = my_fuse_session_loop(se);

    pthread_join(universe_thread, NULL);

    fuse_session_unmount(se);
err_out3:
    fuse_remove_signal_handlers(se);
err_out2:
    fuse_session_destroy(se);
err_out1:
    free(opts.mountpoint);
    fuse_opt_free_args(&args);
    return ret ? 1 : 0;
}

