#include <math.h>
#include <time.h>

#include "universe.h"
#include "matrix.h"

// #include <unistd.h>

struct timespec t0_; 

static
double tdiff(const struct timespec *s, const struct timespec *t) {
    return (s->tv_sec - t->tv_sec) + (s->tv_nsec - t->tv_nsec) * 1.0e-9;
    return (s->tv_sec - t->tv_sec) + (s->tv_nsec - t->tv_nsec) / 1.0e9; // fuck what's better?
}

static
double ttime() {
    static struct timespec t; 
    clock_gettime(CLOCK_MONOTONIC, &t);
    return tdiff(&t, &t0_);
}

static int n_tings_;
static Ting tings_[MAX_TINGS];

static double central_mass = 100;

void get_tings(int *n_tings, Ting **t) {
    *n_tings = n_tings_;
    *t = tings_;
}

void init_universe() {
    clock_gettime(CLOCK_MONOTONIC, &t0_);

    n_tings_ = 8;

//     const float r = 25.34; 
    const float r = 2.34; 

    Ting *t = tings_;
    for (int i=0; i<n_tings_; ++i, ++t) {
        t->mesh = 0;
        float d = (float) n_tings_;
        eulerquat(d, 0, 1, 0, t->ori);
        t->pos[0] = (i+1)*r/d*sin(2*pi* i/d);
        t->pos[1] = (i+1)*r/d*cos(2*pi* i/d);
//         t->pos[2] = i*d*0.2;
        t->pos[2] = 0;
        t->v[0] =  0.20*t->pos[1];
        t->v[1] = -0.20*t->pos[0];
        t->v[2] = -0.0;
        t->mass = 1;
    }

}

static void evolve_ting(float dt, vec3 f, Ting *t) {
    for (int i=3; i--;)
        t->v[i] += dt * t->mass * f[i];

    for (int i=3; i--;)
        t->pos[i] += dt * t->v[i];
}

static const float G = 0.1;
static const vec3 center_universe = {0, 0, 0};

void gravity(float M, float m, const vec3 massx, const vec3 x, vec3 f) {

    diff3(x, massx, f);
//     printvec3(massx);
//     printvec3(x);
//     printvec3(f);
    float rsquare = dot3(f, f);
//     dbg("%d\n", rsquare);

    for (int i=3; i--;) {
        f[i] *= -G*m*M/rsquare ;
    }
}

void evolve() {
    double t = ttime();

    Ting *o = tings_;
    for (int i=n_tings_; i--; o++) {
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};

        vec3 f;
//         printvec3(o->pos);
        gravity(1, o->mass, center_universe, o->pos, f);
        evolve_ting(0.01, f, o);

//         if (i==0)
//             dbg("%f %f %f\n", f[1], o->v[2], o->pos[2]);

//         fuk += 0.3*sin(0.1*t);
//         o->pos[0] += 0.001*sin(0.5*t);
//         dbg("evolve object %d", i);
//         dbg("evolve object %f\n",  o->pos[0]);
//         dbg("evolve fuk % f \n",  fuk);
        dbg("evolve t % f % f \n",  t, sin(0.5*t));
    }
//     sleep(100);
//     nanosleep((const struct timespec[]){{0, 500000000L}}, NULL);
}
