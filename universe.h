#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "matrix.h"

#define MAX_TINGS 10000

typedef struct Thing {
    int mesh;
    quaternion ori;
    vec3 x; // place
    vec3 v; // velocity
    vec3 ω; // angular velocity
    vec3 F; // linear force
    vec3 τ; // torque
    float mass;
} Thing;

typedef struct Universe {
    int n_things;
//     Thing *things;
    Thing things[MAX_TINGS]; /// should it by dynamically allocated?
} Universe;

void evolve(Universe *);
void init_universe(Universe *u);

// void get_tings(int *n_tings, Ting **t);

#ifdef __cplusplus
}
#endif
