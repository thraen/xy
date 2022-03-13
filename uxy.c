#define FUSE_USE_VERSION 34

#include <fuse3/fuse_lowlevel.h>

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <errno.h>
// #include <fcntl.h>
#include <unistd.h>
// #include <assert.h>
#include <errno.h>
#include <pthread.h>

#include "fuse.h"
#include "socket.h"

#include "universe.h"

/// mostly copied from libfuse examples  hello2
/// we have to implement our own main loop, hence we have to use the low level
/// fuse lib.
///  https://libfuse.github.io/doxygen/include_2fuse__lowlevel_8h.html
/// it's restricted to one single thread for fuse multi threads 
///  see
// https://github.com/libfuse/libfuse/blob/master/lib/fuse_loop_mt.c
/// 

//// fuck move this to universe
void universe_spin() {
    while (1) {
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

	return res;
}

int main(int argc, char *argv[])
{
    init_universe(); /// fuck this need to come first and this is not reflected
                     /// in the code. it should return what it initialized 
                     /// and subsequent function should get it as args

    struct fuse_args args = FUSE_ARGS_INIT(argc, argv);
    struct fuse_session *se;
    struct fuse_cmdline_opts opts;
//     struct fuse_loop_config config;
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

    struct fuse_lowlevel_ops fuse_ops = init_fuse();
    se = fuse_session_new(&args, &fuse_ops, sizeof(fuse_ops), NULL);

    if (se == NULL)
        goto err_out1;
    if (fuse_set_signal_handlers(se) != 0)
        goto err_out2;
    if (fuse_session_mount(se, opts.mountpoint) != 0)
        goto err_out3;

    pthread_t universe_thread;
    pthread_create(&universe_thread, NULL, (void *) universe_spin, NULL);

    /// fuck. this doesn't need to be an own thread.
    pthread_t socket_thread;
    pthread_create(&socket_thread, NULL, (void *) sock_server, NULL); //fuck syn fuckoff

    fuse_daemonize(opts.foreground);
    ret = my_fuse_session_loop(se);

    pthread_cancel(universe_thread);
    pthread_cancel(socket_thread);
//     err_exit( pthread_cancel(universe_thread) == -1 );
//     err_exit( pthread_cancel(socket_thread) == -1 );

    pthread_join(universe_thread, NULL);
    pthread_join(socket_thread, NULL);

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

