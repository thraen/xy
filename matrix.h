#ifndef THRAEN_MATRIX_H
#define THRAEN_MATRIX_H

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"

#if defined( __SSE__ ) || defined( __SSE2__ )
#include "xmmintrin.h"
#  define glmm_load(p)      _mm_load_ps(p)
#  define glmm_store(p, a)  _mm_store_ps(p, a)
#endif

#ifdef CGLM_USE_INT_DOMAIN
#  define glmm_shuff1(xmm, z, y, x, w)                                        \
     _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm),                \
                                        _MM_SHUFFLE(z, y, x, w)))
#else
#  define glmm_shuff1(xmm, z, y, x, w)                                        \
       _mm_shuffle_ps(xmm, xmm, _MM_SHUFFLE(z, y, x, w))
#endif

#define glmm_splat(x, lane) glmm_shuff1(x, lane, lane, lane, lane)

#define glmm_splat_x(x) glmm_splat(x, 0)
#define glmm_splat_y(x) glmm_splat(x, 1)
#define glmm_splat_z(x) glmm_splat(x, 2)
#define glmm_splat_w(x) glmm_splat(x, 3)

static inline __m128 glmm_fmadd(__m128 a, __m128 b, __m128 c) {
#ifdef __FMA__ // fuck what is this
//     printf("FMA__");
  return _mm_fmadd_ps(a, b, c);
#else
//     printf("not FMA__");
  return _mm_add_ps(c, _mm_mul_ps(a, b));
#endif
}

#include <string.h> /// memcpy

/// much is inspired by cglm. thanks cglm, but i don't like column major.

#include <math.h>

// fuck

typedef float vec2[2];
typedef float vec3[3];
typedef float vec4[4];

// typedef vec3 M3x3[3]; typedef M3x3 mat3;
// typedef vec4 M4x4[4]; typedef M4x4 mat4;

typedef float M3x3[3][3]; typedef M3x3 mat3;
typedef float M4x4[4][4]; typedef M4x4 mat4;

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

static void load_id4(mat4 m) {
    mat4 tmp = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, };
    memcpy(m, tmp, 16*sizeof(float)); /// fuck optimize
}

static void load_zero4(mat4 m) {
    mat4 tmp = {{ 0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
//     memcpy(m, tmp, 16*sizeof(float));
    memset(m, 0, 16*sizeof(float));
}

static void load_rot4(vec3 axis, float angle, mat4 m) { // dstroys axis!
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

static inline void load_perspective_vul( float fovy,
                                         float aspect,
                                         float n,
                                         float f,
                                         mat4  dst )
{
    load_zero4(dst);

    float focallen = 1.0f / tanf(fovy * 0.5f);

    dst[0][0] =  focallen / aspect;

                dst[1][1] = -focallen;

                              dst[2][2] = n/(f-n);   dst[2][3] =f* n/(f-n);

                              dst[3][2] = -1;
}

static inline void load_perspective( float fovy,
                                     float aspect,
                                     float near,
                                     float far,
                                     mat4  dst )
{
    load_zero4(dst);

    float f  = 1.0f / tanf(fovy * 0.5f);
    float fn = 1.0f / (near - far);

    dst[0][0] = f / aspect;
    dst[1][1] = f;
    dst[2][2] =-(near + far) * fn; // --> - near - far

    dst[2][3] = 1.0f;
    dst[3][2] = 2.0f * near * far * fn;
}

static inline void load_perspective_transp( float fovy,
                                     float aspect,
                                     float near,
                                     float far,
                                     mat4  dst )
{
    load_zero4(dst);

    float f  = 1.0f / tanf(fovy * 0.5f);
    float fn = 1.0f / (near - far);

    dst[0][0] = f / aspect;
    dst[1][1] = f;
    dst[2][2] =-(near + far) * fn;

    dst[3][2] = 1.0f;
    dst[2][3] = 2.0f * near * far * fn;
}


// static inline 
void mul44(mat4 m, mat4 n, mat4 dst)
{
    float d00 =
      m[0][0] * n[0][0] 
    + m[0][1] * n[1][0]
    + m[0][2] * n[2][0]
    + m[0][3] * n[3][0],

    d01 =
      m[0][0] * n[0][1] 
    + m[0][1] * n[1][1]
    + m[0][2] * n[2][1]
    + m[0][3] * n[3][1],

    d02 =
      m[0][0] * n[0][2] 
    + m[0][1] * n[1][2]
    + m[0][2] * n[2][2]
    + m[0][3] * n[3][2],

    d03 =
      m[0][0] * n[0][3] 
    + m[0][1] * n[1][3]
    + m[0][2] * n[2][3]
    + m[0][3] * n[3][3],

    d10 =
      m[1][0] * n[0][0] 
    + m[1][1] * n[1][0]
    + m[1][2] * n[2][0]
    + m[1][3] * n[3][0],

    d11 =
      m[1][0] * n[0][1] 
    + m[1][1] * n[1][1]
    + m[1][2] * n[2][1]
    + m[1][3] * n[3][1],

    d12 =
      m[1][0] * n[0][2] 
    + m[1][1] * n[1][2]
    + m[1][2] * n[2][2]
    + m[1][3] * n[3][2],

    d13 =
      m[1][0] * n[0][3] 
    + m[1][1] * n[1][3]
    + m[1][2] * n[2][3]
    + m[1][3] * n[3][3],

    d20 =
      m[2][0] * n[0][0] 
    + m[2][1] * n[1][0]
    + m[2][2] * n[2][0]
    + m[2][3] * n[3][0],

    d21 =
      m[2][0] * n[0][1] 
    + m[2][1] * n[1][1]
    + m[2][2] * n[2][1]
    + m[2][3] * n[3][1],

    d22 =
      m[2][0] * n[0][2] 
    + m[2][1] * n[1][2]
    + m[2][2] * n[2][2]
    + m[2][3] * n[3][2],

    d23 =
      m[2][0] * n[0][3] 
    + m[2][1] * n[1][3]
    + m[2][2] * n[2][3]
    + m[2][3] * n[3][3],

    d30 =
      m[3][0] * n[0][0] 
    + m[3][1] * n[1][0]
    + m[3][2] * n[2][0]
    + m[3][3] * n[3][0],

    d31 =
      m[3][0] * n[0][1] 
    + m[3][1] * n[1][1]
    + m[3][2] * n[2][1]
    + m[3][3] * n[3][1],

    d32 =
      m[3][0] * n[0][2] 
    + m[3][1] * n[1][2]
    + m[3][2] * n[2][2]
    + m[3][3] * n[3][2],

    d33 =
      m[3][0] * n[0][3] 
    + m[3][1] * n[1][3]
    + m[3][2] * n[2][3]
    + m[3][3] * n[3][3];

    dst[0][0] = d00;
    dst[0][1] = d01;
    dst[0][2] = d02;
    dst[0][3] = d03;
    dst[1][0] = d10;
    dst[1][1] = d11;
    dst[1][2] = d12;
    dst[1][3] = d13;
    dst[2][0] = d20;
    dst[2][1] = d21;
    dst[2][2] = d22;
    dst[2][3] = d23;
    dst[3][0] = d30;
    dst[3][1] = d31;
    dst[3][2] = d32;
    dst[3][3] = d33;
};

/// what the fuck is it with the muls. they are all equally fast, but this one 
/// has way more instructions
// fuck inline 
void mul44_(mat4 m, mat4 n, mat4 dst)
{
    dst[0][0] = 
      m[0][0] * n[0][0] 
    + m[0][1] * n[1][0]
    + m[0][2] * n[2][0]
    + m[0][3] * n[3][0];

    dst[0][1] = 
      m[0][0] * n[0][1] 
    + m[0][1] * n[1][1]
    + m[0][2] * n[2][1]
    + m[0][3] * n[3][1];

    dst[0][2] = 
      m[0][0] * n[0][2] 
    + m[0][1] * n[1][2]
    + m[0][2] * n[2][2]
    + m[0][3] * n[3][2];

    dst[0][3] = 
      m[0][0] * n[0][3] 
    + m[0][1] * n[1][3]
    + m[0][2] * n[2][3]
    + m[0][3] * n[3][3];

    dst[1][0] = 
      m[1][0] * n[0][0] 
    + m[1][1] * n[1][0]
    + m[1][2] * n[2][0]
    + m[1][3] * n[3][0];

    dst[1][1] = 
      m[1][0] * n[0][1] 
    + m[1][1] * n[1][1]
    + m[1][2] * n[2][1]
    + m[1][3] * n[3][1];

    dst[1][2] = 
      m[1][0] * n[0][2] 
    + m[1][1] * n[1][2]
    + m[1][2] * n[2][2]
    + m[1][3] * n[3][2];

    dst[1][3] = 
      m[1][0] * n[0][3] 
    + m[1][1] * n[1][3]
    + m[1][2] * n[2][3]
    + m[1][3] * n[3][3];

    dst[2][0] = 
      m[2][0] * n[0][0] 
    + m[2][1] * n[1][0]
    + m[2][2] * n[2][0]
    + m[2][3] * n[3][0];

    dst[2][1] = 
      m[2][0] * n[0][1] 
    + m[2][1] * n[1][1]
    + m[2][2] * n[2][1]
    + m[2][3] * n[3][1];

    dst[2][2] = 
      m[2][0] * n[0][2] 
    + m[2][1] * n[1][2]
    + m[2][2] * n[2][2]
    + m[2][3] * n[3][2];

    dst[2][3] = 
      m[2][0] * n[0][3] 
    + m[2][1] * n[1][3]
    + m[2][2] * n[2][3]
    + m[2][3] * n[3][3];

    dst[3][0] = 
      m[3][0] * n[0][0] 
    + m[3][1] * n[1][0]
    + m[3][2] * n[2][0]
    + m[3][3] * n[3][0];

    dst[3][1] = 
      m[3][0] * n[0][1] 
    + m[3][1] * n[1][1]
    + m[3][2] * n[2][1]
    + m[3][3] * n[3][1];

    dst[3][2] = 
      m[3][0] * n[0][2] 
    + m[3][1] * n[1][2]
    + m[3][2] * n[2][2]
    + m[3][3] * n[3][2];

    dst[3][3] = 
      m[3][0] * n[0][3] 
    + m[3][1] * n[1][3]
    + m[3][2] * n[2][3]
    + m[3][3] * n[3][3];
}

///// fuck inline
void mul44__(mat4 m, mat4 n, mat4 dst)
{
    float 
        m00 = m[0][0] , m01 = m[0][1] , m02 = m[0][2] , m03 = m[0][3] ,
        m10 = m[1][0] , m11 = m[1][1] , m12 = m[1][2] , m13 = m[1][3] ,
        m20 = m[2][0] , m21 = m[2][1] , m22 = m[2][2] , m23 = m[2][3] ,
        m30 = m[3][0] , m31 = m[3][1] , m32 = m[3][2] , m33 = m[3][3] ,

        n00 = n[0][0] , n01 = n[0][1] , n02 = n[0][2] , n03 = n[0][3] ,
        n10 = n[1][0] , n11 = n[1][1] , n12 = n[1][2] , n13 = n[1][3] ,
        n20 = n[2][0] , n21 = n[2][1] , n22 = n[2][2] , n23 = n[2][3] ,
        n30 = n[3][0] , n31 = n[3][1] , n32 = n[3][2] , n33 = n[3][3] ;

    dst[0][0] = 
      m00 * n00 
    + m01 * n10
    + m02 * n20
    + m03 * n30;

    dst[0][1] = 
      m00 * n01 
    + m01 * n11
    + m02 * n21
    + m03 * n31;

    dst[0][2] = 
      m00 * n02 
    + m01 * n12
    + m02 * n22
    + m03 * n32;

    dst[0][3] = 
      m00 * n03 
    + m01 * n13
    + m02 * n23
    + m03 * n33;

    dst[1][0] = 
      m10 * n00 
    + m11 * n10
    + m12 * n20
    + m13 * n30;

    dst[1][1] = 
      m10 * n01 
    + m11 * n11
    + m12 * n21
    + m13 * n31;

    dst[1][2] = 
      m10 * n02 
    + m11 * n12
    + m12 * n22
    + m13 * n32;

    dst[1][3] = 
      m10 * n03 
    + m11 * n13
    + m12 * n23
    + m13 * n33;

    dst[2][0] = 
      m20 * n00 
    + m21 * n10
    + m22 * n20
    + m23 * n30;

    dst[2][1] = 
      m20 * n01 
    + m21 * n11
    + m22 * n21
    + m23 * n31;

    dst[2][2] = 
      m20 * n02 
    + m21 * n12
    + m22 * n22
    + m23 * n32;

    dst[2][3] = 
      m20 * n03 
    + m21 * n13
    + m22 * n23
    + m23 * n33;

    dst[3][0] = 
      m30 * n00 
    + m31 * n10
    + m32 * n20
    + m33 * n30;

    dst[3][1] = 
      m30 * n01 
    + m31 * n11
    + m32 * n21
    + m33 * n31;

    dst[3][2] = 
      m30 * n02 
    + m31 * n12
    + m32 * n22
    + m33 * n32;

    dst[3][3] = 
      m30 * n03 
    + m31 * n13
    + m32 * n23
    + m33 * n33;
}

// void mul44___foo(mat4 m1, mat4 m2, mat4 dest) {
static inline void mul44___foo(mat4 m1, mat4 m2, mat4 dest) {
  /* D = R * L (Column-Major) */

  __m128 l, r0, r1, r2, r3, v0, v1, v2, v3;

  l  = glmm_load(m1[0]);
  r0 = glmm_load(m2[0]);
  r1 = glmm_load(m2[1]);
  r2 = glmm_load(m2[2]);
  r3 = glmm_load(m2[3]);

  v0 = _mm_mul_ps(glmm_splat_x(r0), l);
  v1 = _mm_mul_ps(glmm_splat_x(r1), l);
  v2 = _mm_mul_ps(glmm_splat_x(r2), l);
  v3 = _mm_mul_ps(glmm_splat_x(r3), l);

  l  = glmm_load(m1[1]);
  v0 = glmm_fmadd(glmm_splat_y(r0), l, v0);
  v1 = glmm_fmadd(glmm_splat_y(r1), l, v1);
  v2 = glmm_fmadd(glmm_splat_y(r2), l, v2);
  v3 = glmm_fmadd(glmm_splat_y(r3), l, v3);

  l  = glmm_load(m1[2]);
  v0 = glmm_fmadd(glmm_splat_z(r0), l, v0);
  v1 = glmm_fmadd(glmm_splat_z(r1), l, v1);
  v2 = glmm_fmadd(glmm_splat_z(r2), l, v2);
  v3 = glmm_fmadd(glmm_splat_z(r3), l, v3);

  l  = glmm_load(m1[3]);
  v0 = glmm_fmadd(glmm_splat_w(r0), l, v0);
  v1 = glmm_fmadd(glmm_splat_w(r1), l, v1);
  v2 = glmm_fmadd(glmm_splat_w(r2), l, v2);
  v3 = glmm_fmadd(glmm_splat_w(r3), l, v3);

  glmm_store(dest[0], v0);
  glmm_store(dest[1], v1);
  glmm_store(dest[2], v2);
  glmm_store(dest[3], v3);
}

static inline void mul4v(mat4 m, vec4 v, vec4 dst) {
    float 
        m00 = m[0][0] , m01 = m[0][1] , m02 = m[0][2] , m03 = m[0][3] ,
        m10 = m[1][0] , m11 = m[1][1] , m12 = m[1][2] , m13 = m[1][3] ,
        m20 = m[2][0] , m21 = m[2][1] , m22 = m[2][2] , m23 = m[2][3] ,
        m30 = m[3][0] , m31 = m[3][1] , m32 = m[3][2] , m33 = m[3][3] ;
        
    float v0 = v[0] , v1 = v[1] , v2 = v[2] , v3 = v[3] ;

    dst[0] = 
      m00 * v0 
    + m01 * v1
    + m02 * v2
    + m03 * v3;

        
    dst[1] = 
      m10 * v0 
    + m11 * v1
    + m12 * v2
    + m13 * v3;

    dst[2] = 
      m20 * v0 
    + m21 * v1
    + m22 * v2
    + m23 * v3;

    dst[3] = 
      m30 * v0 
    + m31 * v1
    + m32 * v2
    + m33 * v3;
}


/// fuck -> .c file
#include <stdio.h> 
void printm4(mat4 m) {
    for (int i=0; i<4; ++i) {
        for (int j=0; j<4; ++j)
            printf("% 3.3f ", m[i][j]);
        printf("\n");
    }
}

void printv4(vec4 v) {
    for (int j=0; j<4; ++j)
        printf("% 3.3f \n", v[j]);
}

//// compiler bug? the pop does not work properly. but it doens't matter, it restores 
//// cmdline arg settings
#pragma GCC diagnostic pop

#endif
