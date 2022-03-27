#include <math.h>
#include <time.h>

#include "universe.h"
#include "matrix.h"

// #include <unistd.h>

static struct timespec t0_; 

// static
// double tdiff(const struct timespec *s, const struct timespec *t) {
//     return (s->tv_sec - t->tv_sec) + (s->tv_nsec - t->tv_nsec) * 1.0e-9;
// }

// static
// double ttime() {
//     static struct timespec t; 
//     clock_gettime(CLOCK_MONOTONIC, &t);
//     return tdiff(&t, &t0_);
// }
#include "time.h"

void init_universe(Universe *u) {
    clock_gettime(CLOCK_MONOTONIC, &t0_);

    u->n_things = 5;

//     const float r = 25.34; 
    const float r = 2.34; 

    Thing *t = u->things;
    for (int i=0; i < u->n_things; ++i, ++t) {
        t->mesh = i%2;
//         t->mesh = 0;
        float d = (float) u->n_things;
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

static
void evolve_thing(float dt, vec3 f, Thing *t) {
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

void evolve(Universe *u) {
    double t = now();

    Thing *ti = u->things;
    for (int i = u->n_things; i--; ti++) {
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};

        vec3 f;
//         printvec3(ti->pos);
        gravity(1, ti->mass, center_universe, ti->pos, f);
        evolve_thing(0.00001, f, ti);

//         if (i==0)
//             dbg("%f %f %f\n", f[1], ti->v[2], ti->pos[2]);

//         fuk += 0.3*sin(0.1*t);
//         ti->pos[0] += 0.001*sin(0.5*t);
//         dbg("evolve object %d", i);
//         if (i==0)
//             dbg("evolve object %f %f %f \n",  ti->pos[0], ti->pos[1], ti->pos[2]);
//         dbg("evolve t % f % f \n",  t, sin(0.5*t));
    }
//     sleep(100);
//     nanosleep((const struct timespec[]){{0, 500000000L}}, NULL);
}
