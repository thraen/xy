#ifndef THRAEN_MATRIX_O__H
#define THRAEN_MATRIX_O__H

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"

#include <math.h>

/// fuck ifdef the print messages
#include "globals.h"

#include <string.h> /// memcpy

//// COLUMN MAJOR memory layout
//// COLUMN first indexing, A[j] is the j-column
//// HOWEVER: * we print row wise
////          * we use macros to define the matrices row wise
////  matrix multiplication order shall be defined by f ° g = M_f * M_g


typedef float vec2[2];
typedef float vec3[3];
typedef float vec4[4];

typedef vec4 mat4[4];

typedef vec4 quaternion;

# define printvec4(v) {fprintf(stderr, "% 2.3f\n% 2.3f\n% 2.3f\n% 2.3f\n", v[0], v[1], v[2], v[3]);}

# define print4vec4(v0, v1, v2, v3)  \
    fprintf(stderr, "% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[0], v1[0], v2[0], v3[0]);\
    fprintf(stderr, "% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[1], v1[1], v2[1], v3[1]);\
    fprintf(stderr, "% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[2], v1[2], v2[2], v3[2]);\
    fprintf(stderr, "% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[3], v1[3], v2[3], v3[3]);

# define printmat4(m) print4vec4(m[0], m[1], m[2], m[3])

# define printquat(q) fprintf(stderr, "% 1.2f + % 1.2f i + % 1.2f j + % 1.2f k", q[0], q[1], q[2], q[3]);

#include <stdio.h>
// void printvec4s(int n, vec4 v0, ...) {
//     va_list ap;
//     va_start(ap, n);
//     char line[n][4*10]; // :/ 10 > len("% 2.3f ")
//     for (; --n;) {
//         sprintf(line[n], "% 2.3f ", va_arg(ap, vec4));
//         line[n] += 4*10;
//     }
//     va_end (ap); 
//     fprintf(stderr, "%s", line[0]);
//     fprintf(stderr, "%s", line[1]);
//     fprintf(stderr, "%s", line[2]);
//     fprintf(stderr, "%s", line[3]);
// }

/// fuck do this with escape sequences. 
void printm4(mat4 m) {
    for (int i=0; i<4; ++i) {
        for (int j=0; j<4; ++j) {
            fprintf(stderr, "% 2.3f ", m[j][i]);
        }
        fprintf(stderr, "\n");
    }
}




static inline 
void eulerquat(float phi, float x, float y, float z,
               quaternion dst)
{
    float sh = sin(phi*0.5f);
    dst[0] = cos(phi*0.5f);
    dst[1] = x*sh;
    dst[2] = y*sh;
    dst[3] = z*sh;
}

static inline 
void mul_quat(const quaternion q, const quaternion p, quaternion dst) {
    float a = q[0], b = q[1], c = q[2], d = q[3],
          w = p[0], x = p[1], y = p[2], z = p[3];
          
    /* we have (a + bi + cj + dk) * (w + xi + yj + zk)
    =     aw +  axi  +  ayj  +  azk
       + biw + bixi  + biyj  + bizk
       + cjw + cjxi  + cjyj  + cjzk
       + dkw + dkxi  + dkyj  + dkzk   

    =    aw  + bixi + cjyj + dkzk
       + axi +  biw + cjzk + dkyj  
       + ayj + bizk +  cjw + dkxi  
       + azk + biyj + cjxi +  dkw    

    =     aw -  bx  -   cy -   dz
       + axi +  bwi + czjk + dykj  
       + ayj + bzik +  cjw + dxki  
       + azk + byij + cxji +  dwk     

  with i² = j² = k² =-1 , ij = -ji = k, jk=-kj=i, ik=-ki=-j

    =      aw - bx - cy - dz
       + ( ax + bw + cz - dy )i
       + ( ay - bz + cw + dx )j  
       + ( az + by - cx + dw )k   
     */

    dst[0] = a*w - b*x - c*y - d*z;
    dst[1] = a*x + b*w + c*z - d*y;
    dst[2] = a*y + c*w - b*z + d*x;
    dst[3] = a*z + d*w + b*y - c*x;
}

// void mul_quat(quaternion q, quaternion p, quaternion dst)
// {
//  float p0 = p[0];
//  float p1 = p[1];
//  float p2 = p[2];
//  float p3 = p[3];
//  float q0 = q[0];
//  float q1 = q[1];
//  float q2 = q[2];
//  float q3 = q[3];
//   dst[0] = p0*q0 - p1*q1 - p2*q2 - p3*q3;
//   dst[1] = p1*q0 + p0*q1 + p2*q3 - p3*q2;
//   dst[2] = p2*q0 + p0*q2 + p3*q1 - p1*q3;
//   dst[3] = p3*q0 + p0*q3 + p1*q2 - p2*q1;
// }



static inline
void invert_quat(quaternion q, quaternion dst) {
    float a = q[0], b = q[1], c = q[2], d = q[3];
    float norm = 1/(a*a + b*b + c*c + d*d);
    dst[0] =  a * norm;
    dst[1] = -b * norm;
    dst[2] = -c * norm;
    dst[3] = -d * norm;
}


static inline
void conjugate_quat(const quaternion q, quaternion dst) {
    float a = q[0], b = q[1], c = q[2], d = q[3];
    dst[0] =  a;
    dst[1] = -b;
    dst[2] = -c;
    dst[3] = -d;
}

static inline
void conjugate_by(const quaternion q, const quaternion p, quaternion dst) {
    ///q p q⁻¹ 
    mul_quat(q, p, dst);
//     invert_quat(q, q);

    quaternion tmp; /// fuck fuck  no need for tmp!
    conjugate_quat(q, tmp); /// fuck! only for unit quats
    mul_quat(dst, tmp, dst);
}

static inline
void quatrot_mat4(const quaternion unit_q, mat4 m, mat4 dst) {
    ///q p q⁻¹ 
    quaternion tmp;
    quaternion tmp2; /// fuck need the tmp?
    for (int j=0; j<3; ++j) {
        printquat(unit_q);
        tmp[0] = 0;
        tmp[1] = m[j][0];
        tmp[2] = m[j][1];
        tmp[3] = m[j][2];
//         {printf("\nfuck>>\n");asm("int $3");}
        conjugate_by(unit_q, tmp, tmp2);
//         conjugate_by(tmp, unit_q, tmp2);
        dst[j][0] = tmp2[1];
        dst[j][1] = tmp2[2];
        dst[j][2] = tmp2[3];

        dbg("j %d\n", j);
        printvec4(tmp);
        dbg("\n");
        printquat(tmp);
        dbg("\n\n");
        printvec4(tmp2);
        dbg("\n");
        printquat(tmp2);
        dbg("\n\n");
        printvec4(dst[j]);
        dbg("---\n");

//         tmp[1] = m[0][j];
//         tmp[2] = m[1][j];
//         tmp[3] = m[2][j];
//         conjugate_by(unit_q, tmp, tmp2);
//         dst[0] [j]= tmp2[1];
//         dst[1] [j]= tmp2[2];
//         dst[2] [j]= tmp2[3];
    }
}


static inline void cpmat4(mat4 s, mat4 d)  {
    memcpy(d, s, 16*sizeof(float)); /// fuck optimize
}

void load_id4(mat4 m) {
    mat4 tmp = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, };
    cpmat4(tmp, m);
}

__attribute__((optimize("unroll-loops"))) /// fuck does that even help?
static inline
void mul_v4(vec4 v, float s, vec4 dst) {
    /// al the same.
//     float d0 = v[0]*s;
//     float d1 = v[1]*s;
//     float d2 = v[2]*s;
//     float d3 = v[3]*s;
//     dst[0] = d0; 
//     dst[1] = d1; 
//     dst[2] = d2; 
//     dst[3] = d3; 

//     dst[0] = v[0]*s; 
//     dst[1] = v[1]*s; 
//     dst[2] = v[2]*s; 
//     dst[3] = v[3]*s; 

    for (int j=4; j--;) *dst++ = *(v++) * s;
}

static inline
void mulgleich_v4_in(float s, vec4 dst) {
    dst[0] *= s; 
    dst[1] *= s; 
    dst[2] *= s; 
    dst[3] *= s; 
}


// __attribute__((optimize("unroll-loops"))) /// fuck does that even help?
// static inline
// void add_v4(vec4 v, vec4 w, vec4 dst) {
//     for (int i=4; i--;) *dst++ = *(v++) +*(w++);
// }

__attribute__((optimize("unroll-loops"))) /// fuck does that even help?
static inline
void add_v4(vec4 v, vec4 w, vec4 dst) {
//     for (int i=4; i--;) {
//         dst[i] = v[i] + w[i];
//     }

    for (int i=0; i<4;++i) {
        dst[i] = v[i] + w[i];
    }

//     dst[0] = v[0];
//     dst[1] = v[1];
//     dst[2] = v[2];
//     dst[3] = v[3];

//     dst[0]+=w[0];
//     dst[1]+=w[1];
//     dst[2]+=w[2];
//     dst[3]+=w[3];

}

//// fuck wrong transposed! just for measurements here
static inline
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

///// fuck this one is transposed! it's written in row-first indexing notatoin
/////  but fast
static inline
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

/// we like to define a matrix in normal math-like row-wise manner.
/// the macro transposes into column machine representation
#define _mat4( a00, a01, a02, a03,      \
               a10, a11, a12, a13,      \
               a20, a21, a22, a23,      \
               a30, a31, a32, a33 )     \
                                        \
          {  { a00, a10, a20, a30 },    \
             { a01, a11, a21, a31 },    \
             { a02, a12, a22, a32 },    \
             { a03, a13, a23, a33 }, }


void load_translation(vec3 v, mat4 dst) { //NOLINT
    mat4 m = _mat4(                                         \
                       1.0f,    0.0f,    0.0f,    v[0],     \
                       0.0f,    1.0f,    0.0f,    v[1],     \
                       0.0f,    0.0f,    1.0f,    v[2],     \
                       0.0f,    0.0f,    0.0f,    1.0f      \
                  );

    cpmat4(m, dst);
}

void load_perspective( float aspect_ratio,
                       float clip_near, float clip_far,
                       mat4 dst )
{
    float f = clip_far; float n = clip_near;

    float xx   = 1.0f;
    float yy   = aspect_ratio;
    float _dfn = 1/(f-n);

    mat4 m = _mat4(                                         \
                        xx ,    0.0f,    0.0f,    0.0f,     \
                       0.0f,     yy ,    0.0f,    0.0f,     \
                       0.0f,    0.0f,    0.03f,   -0.01f,     \
                       0.0f,    0.0f,    1.0f,    0.0f      \
                  );
    /*
    mat4 m = _mat4(                                         \
                        xx ,    0.0f,    0.0f,    0.0f,     \
                       0.0f,     yy ,    0.0f,    0.0f,     \
                       0.0f,    0.0f,    _dfn,  -n*_dfn,    \
                       0.0f,    0.0f,    1.0f,    0.0f      \
                  );

    */
    /*
    mat4 m = _mat4(                                         \
                       n* xx ,    0.0f,    0.0f,    0.0f,     \
                       0.0f,    n* yy ,    0.0f,    0.0f,     \
                       0.0f,    0.0f,   n* _dfn,   f*n*_dfn,    \
                       0.0f,    0.0f,    1.0f,    0.0f      \
                  );

*/
    cpmat4(m, dst);
}


/// fuck optimize
__attribute__((optimize("unroll-loops"))) /// fuck does that even help? - yes, it does. 
static inline
void mul44(mat4 m, mat4 n, mat4 dst) {
    //// with index column first, we have:
    /// (A⋅B)₀ = (A⋅B)⋅e₀ =  A⋅(B⋅e₀) = A⋅B₀ =  A₀b₀₀ + A₁b₀₁ + A₂b₀₂ + A₃b₀₃  

//     vec4 tmp;
//     for (int j=4;j--;) {
//         int i=3;
//         mul_v4(m[i], n[j][i], dst[j]);
//         for (;i--;) {
//             mul_v4(m[i], n[j][i], tmp);
//             add_v4(dst[j], tmp , dst[j]);
//         }
//     }

    vec4 tmp;
    for (int j=0;j<4;++j) {
        int i=0;
        mul_v4(m[i], n[j][i], dst[j]);
        for (i=1;i<4;++i) {
            mul_v4(m[i], n[j][i], tmp);
            add_v4(dst[j], tmp , dst[j]);
        }
    }
}

static void load_zero4(mat4 m) {
    memset(m, 0, 16*sizeof(float));
}

#pragma GCC diagnostic pop
#endif
