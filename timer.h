#ifndef THRTIMER_H
#define THRTIMER_H

#define __init_timer()  timespec ___t0, ___T; long ___tdiff; long ___ravg = -1
#define __reset_timer()  ___ravg = -1
#define __start_timer() clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &___t0)
#define __stop_timer()  clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &___T); \
                        ___tdiff =  (___T.tv_sec  - ___t0.tv_sec) * (long)1e9 + (___T.tv_nsec - ___t0.tv_nsec) ; \
                        ___ravg  =  (___ravg==-1) ? ___tdiff : 0.01 * (___ravg * (100-1) + ___tdiff) ; \

// #define __print_timer() fprintf( stderr, "it took %12lu nanoseconds, %12lu on average.\n", ___tdiff, ___ravg )
#define __print_timer() fprintf( stderr, "it took %12lu nanoseconds on average.\n", ___ravg )

#define __print_timer() fprintf( stderr, "it took %12lu nanoseconds on average.\n", ___ravg ) \

#define TIMEDN(RETRIES,...)                        \
    fprintf(stderr, "trying " #__VA_ARGS__" %d times.\n", RETRIES);                               \
    for (int i=0; i<RETRIES; ++i) {       \
        __start_timer();                  \
        __VA_ARGS__;                      \
        __stop_timer();                   \
    }                                     \
    __print_timer()

#define TIMED(...) TIMEDN(5000, __VA_ARGS__)

#endif
