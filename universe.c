#include <math.h>
#include <time.h>
#include <assert.h>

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

void make_thing( Universe *u, 
                 const vec3 x, const vec3 v,
                 const vec3 θ, const vec3 ω )
{
    Thing *t = u->things + (u->n_things++);
    assert(u->n_things < MAX_TINGS);
    t->mesh = 1;

    dbg("make_thing %d\n", u->n_things);
    t->mass = 1;

    cpvec3(x, t->x);
    cpvec3(v, t->v);
    cpvec4(θ, t->θ);
    cpvec3(ω, t->ω);
}

void init_universe(Universe *u) {
    clock_gettime(CLOCK_MONOTONIC, &t0_);

//     const float r = 25.34; 
    const float r = 2.34; 

    vec3 pos[] = {
//         { 0, 0, 0}, /// gravity singularity at 0
        { 1, 0, 0},
        { 0, 1, 0},
        {-1, 0, 0},
        { 0,-1, 0},
        { 0, 0,-1},
        { 0, 0, 1},
        {-1, 0,-1},
        { 0,-1,-1},
        { 0, 0,-1},
        { 0, 0, 1},
    };
    u->n_things = arrlen(pos);

//     u->n_things = 10;

    Thing *t = u->things;
    for (int i=0; i < u->n_things; ++i, ++t) {
//         t->mesh = (i)%4;
        t->mesh = 3;
        float d = (float) u->n_things;

        setvec4(1, 0, 0, 0, t->θ ); // fuck why?
//         setvec4(0, 1/sqrt(3), 1/sqrt(3), -1/sqrt(3), t->θ );
        
        cpvec3(pos[i], t->x);

//         t->x[0] = (i+3)*r /d *sin(2*pi* i/d);
//         t->x[1] = (i+3)*r /d *cos(2*pi* i/d);
//         t->x[2] = 0;

        t->v[0] =  0.38*t->x[1];
        t->v[1] = -0.38*t->x[0];
        t->v[2] =  0.38*t->x[0];
//         t->v[2] = -0.0;

//         memset( t->v, 0, sizeof(t->v) );

        memset( t->ω, 0, sizeof(t->ω) );
        memset( t->F, 0, sizeof(t->F) );
        memset( t->τ, 0, sizeof(t->τ) );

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
        t->ω[i] += dt * t->τ[i] / I;
//         t->ω[i] += dt * 1000.1;
//         if (t->τ[i] > 0) dbg("%d", i);
//         t->ω[i] = 1.0 * t->τ[i]; // fuck only for testing
    }

    vec4 axisz; setvec4(0, 0, 0, 1, axisz);
    conjugate_by(t->θ, axisz, axisz);
    quaternion qrotz;
    eulerquat(t->ω[2]*dt, axisz[1], axisz[2], axisz[3], qrotz);
    mul_quat(qrotz, t->θ, t->θ);

    vec4 axisy; setvec4(0, 0, 1, 0, axisy);
    conjugate_by(t->θ, axisy, axisy);
    quaternion qroty;
    eulerquat(t->ω[0]*dt, axisy[1], axisy[2], axisy[3], qroty);
    mul_quat(qroty, t->θ, t->θ);

    vec4 axisx; setvec4(0, 1, 0, 0, axisx);
    conjugate_by(t->θ, axisx, axisx);
    quaternion qrotx;
    eulerquat(t->ω[1]*dt, axisx[1], axisx[2], axisx[3], qrotx);
    mul_quat(qrotx, t->θ, t->θ);

    normalize_quat(t->θ); /// fuck when exactly do that?

//     t->ω[0] = 1.0;

    // fuck we can leave them constructed and just use the angle
//     quaternion rotx, roty, rotz;
//     eulerquat( t->ω[0] * dt, 1, 0, 0, rotx );
//     eulerquat( t->ω[1] * dt, 0, 1, 0, roty );
//     eulerquat( t->ω[2] * dt, 0, 0, 1, rotz );

//     quaternion tmp;
//     setvec4(1, 0, 0, 0, tmp);
//     mul_quat( rotx, tmp, tmp);
//     mul_quat( roty, tmp, tmp);
//     mul_quat( rotz, tmp, tmp);

//     conjugate_by( tmp, t->θ , t->θ );

//     dbg("τ ") ; printvec3r( t->τ ) endl;
//     dbg("ω ") ; printvec3r( t->ω ) endl;
//     dbg("x ") ; printvec3r( t->x ) endl;

//     dbg("rot") ;printquat(rotx); endl;
//     dbg("θ  "); printquat( t->θ); endl;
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

        vec3 f; memset( f, 0, sizeof(f) );
//         printvec3(ti->x);
        gravity(1, ti->mass, center_universe, ti->x, f);
        evolve_thing(0.001, f, ti);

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
