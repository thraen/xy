#define FUSE_USE_VERSION 34

#include <fuse3/fuse_lowlevel.h>

#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <assert.h>

#include <pthread.h>
#include "universe.h"

static int n_tings_ = 0; // fuck accessor synchronize
static Ting *tings_; // fuck accessor synchronize

/// mostly copied from libfuse examples hello2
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

struct fuse_lowlevel_ops init_fuse() {

    get_tings(&n_tings_, &tings_);
    assert(n_tings_ > 0);

    struct fuse_lowlevel_ops fuse_ops = {
            .lookup         = _lookup,
            .getattr        = _getattr,
            .readdir        = _readdir,
            .open           = _open,
            .read           = _read,
    };

    return fuse_ops;
}
