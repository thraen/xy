#ifndef THRAEN_MATRIX_H
#define THRAEN_MATRIX_H

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"

/// much of this is stolen from cglm. thanks cglm. since I copied, this is also MIT licensed

#include <math.h>

typedef float vec2[2];
typedef float vec3[3];
typedef float vec4[4];

typedef vec3 M3x3[3]; typedef M3x3 mat3;
typedef vec4 M4x4[4]; typedef M4x4 mat4;

static inline float dot3(const vec3 a, const vec3 b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static inline float norm3(const vec3 v) {
  return sqrtf(dot3(v,v));
}

static inline void normalize3(vec3 v) {
    float n = norm3(v);
    v[0] /= n;
    v[1] /= n;
    v[2] /= n;
}

#define id33init {  \
    { 1, 0, 0 },  \
    { 0, 1, 0 },  \
    { 0, 0, 1 },  \
}

#define id44init {  \
    { 1, 0, 0, 0 },  \
    { 0, 1, 0, 0 },  \
    { 0, 0, 1, 0 },  \
    { 0, 0, 0, 1 },  \
}

static inline void cp_mat3(mat3 src, mat3 dst) {
  dst[0][0] = src[0][0];  dst[1][0] = src[1][0];
  dst[0][1] = src[0][1];  dst[1][1] = src[1][1];
  dst[0][2] = src[0][2];  dst[1][2] = src[1][2];

  dst[2][0] = src[2][0];  
  dst[2][1] = src[2][1];  
  dst[2][2] = src[2][2];  
}

static inline void cp_mat4(mat4 src, mat4 dst) {
  dst[0][0] = src[0][0];  dst[1][0] = src[1][0];
  dst[0][1] = src[0][1];  dst[1][1] = src[1][1];
  dst[0][2] = src[0][2];  dst[1][2] = src[1][2];
  dst[0][3] = src[0][3];  dst[1][3] = src[1][3];

  dst[2][0] = src[2][0];  dst[3][0] = src[3][0];
  dst[2][1] = src[2][1];  dst[3][1] = src[3][1];
  dst[2][2] = src[2][2];  dst[3][2] = src[3][2];
  dst[2][3] = src[2][3];  dst[3][3] = src[3][3];
}

static void load_id4(mat4 m) {
//     cp_mat4((mat4) id4init, m);
    mat4 id = id44init;
    cp_mat4(id, m);
}

static void load_rot4(vec3 axis, float angle, mat4 m) { // destroys axis!
  float cosa = cosf(angle);
  float sina = sin(angle);

  normalize3(axis);

  /// assign rowwise
  m[0][0] = axis[0] * (1-cosa);  m[0][0] *= axis[0];  m[0][0] += cosa ;  
  m[0][1] = axis[0] * (1-cosa);  m[0][1] *= axis[1];  m[0][1] += axis[2]*sina;  
  m[0][2] = axis[0] * (1-cosa);  m[0][2] *= axis[2];  m[0][2] -= axis[1]*sina;  
  m[0][3] = 0;

  m[1][0] = axis[1] * (1-cosa);  m[1][0] *= axis[0];  m[1][0] -= axis[2]*sina;  
  m[1][1] = axis[1] * (1-cosa);  m[1][1] *= axis[1];  m[1][1] += cosa;      
  m[1][2] = axis[1] * (1-cosa);  m[1][2] *= axis[2];  m[1][2] += axis[0]*sina;  
  m[1][3] = 0;

  m[2][0] = axis[2] * (1-cosa);  m[2][0] *= axis[0];  m[2][0] += axis[1] * sina;
  m[2][1] = axis[2] * (1-cosa);  m[2][1] *= axis[1];  m[2][1] -= axis[0] * sina;
  m[2][2] = axis[2] * (1-cosa);  m[2][2] *= axis[2];  m[2][2] += cosa;  
  m[2][3] = 0;

  m[3][0] = m[3][1] = m[3][2] = 0.0f; m[3][3] = 1.0f;
}


#pragma GCC diagnostic pop
#endif
