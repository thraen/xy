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


//     const float r = 25.34; 
    const float r = 2.34; 

    vec3 pos[] = {
        { 0, 0, 0}, /// gravity singularity at 0
//         { 1, 0, 0},
//         { 0, 1, 0},
//         {-1, 0, 0},
//         { 0,-1, 0},
//         { 0, 0,-1},
//         { 0, 0, 1},
//         {-1, 0,-1},
//         { 0,-1,-1},
//         { 0, 0,-1},
//         { 0, 0, 1},
    };
    u->n_things = arrlen(pos);

//     u->n_things = 10;

    Thing *t = u->things;
    for (int i=0; i < u->n_things; ++i, ++t) {
//         t->mesh = (i)%4;
        t->mesh = 0;
        float d = (float) u->n_things;

        setvec4(1, 0, 0, 0, t->ori); // fuck why?
//         setvec4(0, 0, 1, 0, t->ori);
//         setvec4(0, 1/sqrt(3), 1/sqrt(3), -1/sqrt(3), t->ori);

//         eulerquat(0, 1, 0, 0, t->ori);
//         eulerquat(d, 0, 1, 0, t->ori);
//         eulerquat(0, 1/sqrt(3), 1/sqrt(3), 1/sqrt(3), t->ori);
//         eulerquat(0, 1, 1, -1, t->ori);
        
        memcpy(t->x, pos[i], sizeof(pos));

//         t->x[0] = (i+3)*r /d *sin(2*pi* i/d);
//         t->x[1] = (i+3)*r /d *cos(2*pi* i/d);
//         t->x[2] = 0;

        t->v[0] =  0.28*t->x[1];
        t->v[1] = -0.28*t->x[0];
        t->v[2] = -0.0;

        setvec3( 0, 0, 0, t->ω);
        setvec3( 0, 0, 0, t->F);
        setvec3( 0, 0, 0, t->τ);

        t->mass = 1;
    }
}

// https://de.wikipedia.org/wiki/Starrk%C3%B6rpersimulation
// https://en.wikipedia.org/wiki/Rigid_body_dynamics
// https://en.wikipedia.org/wiki/Moment_of_inertia#Point_mass
static
void evolve_thing(float dt, vec3 f, Thing *t) {
//     printvec3(t->F);
    /// apply linear force
    for (int i=3; i--;) {
        t->v[i] += dt *  (f[i] + t->F[i]) / t->mass;
        t->x[i] += dt * t->v[i];
    }

    /// apply torque: spherical thing where angular intertia moments along 
    /// all axes are same Iⱼ = Iᵢ = Iₖ ~ m 
    /// demtroeder 151:
    //  T = ( dL/dt )ₖ  = ( dL/dt )ᵣ - ω × L 
    //   
    //  Tᵢ = Iᵢ (dωᵢ/dt) + (Iⱼ - Iₖ)ωⱼωₖ 

    const float I = 1 * t->mass;
    for (int i=3; i--;) {
//         t->ω[i] += dt * t->τ[i] / I;
//         t->ω[i] += dt * 1000.1;
//         if (t->τ[i] > 0) dbg("%d", i);

        t->ω[i] = 100.0 * t->τ[i]; // fuck only for testing
    }

//     t->ω[0] = 1.0;

    // fuck we can leave them constructed and just use the angle
    quaternion rotx, roty, rotz;
    eulerquat( t->ω[0] * dt, 1, 0, 0, rotx );
    eulerquat( t->ω[1] * dt, 0, 1, 0, roty );
    eulerquat( t->ω[2] * dt, 0, 0, 1, rotz );


    quaternion tmp;
    setvec4(1, 0, 0, 0, tmp);
    mul_quat( rotx, tmp, tmp);
    mul_quat( roty, tmp, tmp);
    mul_quat( rotz, tmp, tmp);

    conjugate_by( tmp, t->ori, t->ori);

//     eulerquat( t->ω[1] * dt, 0, 1, 0, roty );
//     eulerquat( t->ω[2] * dt, 0, 0, 1, rotz );

//     dbg("ω ") ; printvec3r( t->ω ) endl;

//     conjugate_by( rotx, t->ori, t->ori);
//     conjugate_by( roty, t->ori, t->ori);
//     conjugate_by( rotz, t->ori, t->ori);

//     dbg("rot") ;printquat(rotx); endl;
//     dbg("ori"); printquat( t->ori); endl;
//     dbg("tmp") ;printquat(tmp); endl;


//     for (int i=3; i--;)
//         t->ω[i] += dt * t->τ[i] / I;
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
    if (rsquare < 0.0002) return;

    for (int i=3; i--;) {
        f[i] *= -G*m*M/rsquare ;
    }
}

void evolve(Universe *u) {
//     double t = now();

    Thing *ti = u->things;
    for (int i = u->n_things; i--; ti++) {
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};
//         vec3 f = {0,  0, 0.001*sin(0.5*t)};

        vec3 f;
//         printvec3(ti->x);
        gravity(1, ti->mass, center_universe, ti->x, f);
        evolve_thing(0.000001, f, ti);

//         if (i==0)
//             dbg("%f %f %f\n", f[1], ti->v[2], ti->x[2]);

//         fuk += 0.3*sin(0.1*t);
//         ti->x[0] += 0.001*sin(0.5*t);
//         dbg("evolve object %d", i);
//         if (i==0)
//             dbg("evolve object %f %f %f \n",  ti->x[0], ti->x[1], ti->x[2]);
//         dbg("evolve t % f % f \n",  t, sin(0.5*t));
    }
//     sleep(100);
//     nanosleep((const struct timespec[]){{0, 500000000L}}, NULL);
}
