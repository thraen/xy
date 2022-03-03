#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "matrix.h"

#define MAX_TINGS 10000

typedef struct Ting {
    int mesh;
    quaternion ori;
    vec3 pos;
    vec3 v;
    float mass;
} Ting;

void evolve();
void init_universe();
void get_tings(int *n_tings, Ting **t);

#ifdef __cplusplus
}
#endif
