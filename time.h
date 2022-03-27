#include <time.h>

static struct timespec t0_; 

static
double tdiff(const struct timespec *s, const struct timespec *t) {
    return (s->tv_sec - t->tv_sec) + (s->tv_nsec - t->tv_nsec) * 1.0e-9;
}

static
double now() {
    static struct timespec t; 
    clock_gettime(CLOCK_MONOTONIC, &t);
    return tdiff(&t, &t0_);
}
