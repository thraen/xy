#ifndef THRAEN_MATRIX_O__H
#define THRAEN_MATRIX_O__H

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"

//// COLUMN MAJOR memory layout
//// COLUMN first indexing A[j] is the j-column
//// BUT: we still print rowwise, like in math.
////  matrix multiplication order f ° g = M_f * M_g


typedef float _vec4[4];
// typedef struct {
//     float x, y, z, w;
// }_vec4[4];

typedef _vec4 _mat4[4];

#include <string.h>

static inline void _cpmat4(_mat4 s, _mat4 d)  {
    memcpy(d, s, 16*sizeof(float)); /// fuck optimize
}

void _load_id(_mat4 m) {
    _mat4 tmp = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, };
    _cpmat4(tmp, m);
}

// static inline 
void _mul44t(_mat4 m, _mat4 n, _mat4 dst)
{
    /// fuck this is written in row-first notation. so it computes
    ///   transposed(m) * transposed(n) = transposed(n*m)
    /// check optimization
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

};

/// fuck!
static inline
void _mul44(_mat4 m, _mat4 n, _mat4 dst) {
    _mul44t(n, m, dst);
}


static void _load_zero4(_mat4 m) {
    memset(m, 0, 16*sizeof(float));
}

#include <stdio.h>
void _printm4(_mat4 m) {
    for (int i=0; i<4; ++i) {
        for (int j=0; j<4; ++j) {
            fprintf(stderr, "% 2.3f ", m[j][i]);
        }
        fprintf(stderr, "\n");
    }
}


#pragma GCC diagnostic pop
#endif
