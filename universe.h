#pragma once

#include "matrix.h"

#define MAX_TINGS 10000

typedef struct Control {
    int thing;   // what we control
    vec3 τ;      // torque
    vec3 F;      // force
    int pew;     // fire laser on/off
} Control;

typedef struct Thing {
    int mesh;
    vec3 x;         // place
    vec3 v;         // velocity
    quaternion θ;   // orientation
    vec3 ω;         // angular velocity, fuck: should the velocity also be quat?
    vec3 F;         // linear force
    vec3 τ;         // torque
    float mass;
} Thing;

typedef struct Universe {
    int n_things;
//     Thing *things;
    Thing things[MAX_TINGS]; /// should it by dynamically allocated?
} Universe;

void apply_control( Control c, Universe *u );

void evolve(Universe *u);

void make_thing( Universe *u, 
                 const vec3 x, const vec3 v,
                 const vec3 θ, const vec3 ω );

void init_universe(Universe *u);
