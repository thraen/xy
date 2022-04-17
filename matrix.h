#pragma once

//ت  ة

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"

#include <math.h>

/// fuck ifdef the print messages
#include "globals.h"

#include <string.h> /// memcpy

//// COLUMN MAJOR memory layout
//// COLUMN first indexing, A[j] is the j-column
//// HOWEVER: * we print matrices row wise
////          * we use macros to define the matrices row wise
////  matrix multiplication order shall be defined by f ° g = M_f * M_g


typedef float vec2[2];
typedef float vec3[3];
typedef float vec4[4];

typedef vec4 mat4[4];

typedef vec4 quaternion;

static inline void cpvec3(const vec3 s, vec3 d)  {
    memcpy(d, s, 3*sizeof(s[0]));
}

static inline void cpvec4(const vec4 s, vec4 d)  {
    memcpy(d, s, 4*sizeof(s[0]));
}

static inline void cpmat4(const mat4 s, mat4 d)  {
    memcpy(d, s, 16*sizeof(s[0][0]));
}

#define setvec3(x, y, z, d) {d[0] = x; d[1] = y; d[2] = z;}
// #define splat3(v) v[0], v[1], v[2]

#define setvec4(x, y, z, w, d) {d[0] = x; d[1] = y; d[2] = z; d[3] = w;}
// #define splat4(v) v[0], v[1], v[2], v[3]

static const vec3 e₁ = {1, 0, 0};
static const vec3 e₂ = {0, 1, 0};
static const vec3 e₃ = {0, 0, 1};

#define printvec3(v) {fprintf(stderr, "% 2.3f\n% 2.3f\n% 2.3f\n", v[0], v[1], v[2]);}
#define printvec3r(v) {fprintf(stderr, "% 2.3f% 2.3f% 2.3f", v[0], v[1], v[2]);}

#define printvec4(v) {fprintf(stderr, "% 2.3f\n% 2.3f\n% 2.3f\n% 2.3f\n", v[0], v[1], v[2], v[3]);}
#define printvec4r(v) {fprintf(stderr, "% 2.3f % 2.3f % 2.3f % 2.3f", v[0], v[1], v[2], v[3]);}

#define print4vec4(v0, v1, v2, v3) { \
    fprintf(stderr, "% 1.3f  % 1.3f  % 1.3f  % 1.3f\n", v0[0], v1[0], v2[0], v3[0]);\
    fprintf(stderr, "% 1.3f  % 1.3f  % 1.3f  % 1.3f\n", v0[1], v1[1], v2[1], v3[1]);\
    fprintf(stderr, "% 1.3f  % 1.3f  % 1.3f  % 1.3f\n", v0[2], v1[2], v2[2], v3[2]);\
    fprintf(stderr, "% 1.3f  % 1.3f  % 1.3f  % 1.3f\n", v0[3], v1[3], v2[3], v3[3]);\
}

#define printmat4(m) print4vec4(m[0], m[1], m[2], m[3])

#define printquat(q) fprintf(stderr, "% 1.2f + % 1.2f i + % 1.2f j + % 1.2f k", q[0], q[1], q[2], q[3])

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
static 
void printm4(const mat4 m) {
    for (int i=0; i<4; ++i) {
        for (int j=0; j<4; ++j) {
            fprintf(stderr, "% 2.3f ", m[j][i]);
        }
        fprintf(stderr, "\n");
    }
}

static inline
float dot3(const vec3 v, const vec3 w) {
    return v[0]*w[0] + v[1]*w[1] + v[2]*w[2];
}

static inline
void diff3(const vec3 v, const vec3 w, vec3 dst) {
    dst[0] = v[0]-w[0]; dst[1] = v[1]-w[1]; dst[2] = v[2]-w[2];
}

static inline
void negate3(const vec3 w, vec3 dst) {
    dst[0] = -w[0]; dst[1] = -w[1]; dst[2] = -w[2];
}

/// fuck rename
static inline 
void eulerquat(float φ, float x, float y, float z,
               quaternion dst)
{
    float sh = sin(φ * 0.5f);
    dst[0] = cos(φ * 0.5f);
    dst[1] = x*sh;
    dst[2] = y*sh;
    dst[3] = z*sh;
}

// #define splat3(v) v[0], v[1], v[2]
// static inline 
// void expqv(float φ, vec3 v, quaternion dst) {
//     eulerquat(φ, splat3( v ), dst);
// }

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

//// this is only useful for quat_rot_vec
/// computes qp with p = (0, v)
static inline 
void mul_quat_veq_quat(const quaternion q, const vec3 v, quaternion dst) {
    /// like mul_quat, but we set p = (0, v) 
    ///  => p[0] = 0, p[1] = v[0], p[2] = v[1], ...
    float a = q[0], b = q[1], c = q[2], d = q[3];
    const float w = 0;
    float x = v[0], y = v[1], z = v[2];
          
    dst[0] = a*w - b*x - c*y - d*z;
    dst[1] = a*x + b*w + c*z - d*y;
    dst[2] = a*y + c*w - b*z + d*x;
    dst[3] = a*z + d*w + b*y - c*x;
}

/// this is only useful for quat_rot_vec
/// computes vector qp[1,2,3], discarding q[0]
static inline 
void mul_quat_quat_vec(const quaternion q, const quaternion p, vec3 dst) {
    float a = q[0], b = q[1], c = q[2], d = q[3],
          w = p[0], x = p[1], y = p[2], z = p[3];
    float r0, r1, r2, r3;
    r0 = a*w - b*x - c*y - d*z;
    r1 = a*x + b*w + c*z - d*y;
    r2 = a*y + c*w - b*z + d*x;
    r3 = a*z + d*w + b*y - c*x;
//     dst[0] = r0;
    dst[0] = r1;
    dst[1] = r2;
    dst[2] = r3;
//     dbg("%f %f %f %f\n", r0, r1, r2, r3);
}

static inline
void invert_quat_bang(quaternion q) {
    float a = q[0], b = q[1], c = q[2], d = q[3];
    float norm = 1/(a*a + b*b + c*c + d*d);
    q[0] *=  norm;
    q[1] *= -norm;
    q[2] *= -norm;
    q[3] *= -norm;
}

static
void invert_unit_quat_bang(quaternion q) {
    q[1] = -q[1];
    q[2] = -q[2];
    q[3] = -q[3];
}

static
void invert_unit_quat(const quaternion q, quaternion p) {
    p[0] =  q[0];
    p[1] = -q[1];
    p[2] = -q[2];
    p[3] = -q[3];
}

static inline
void normalize_quat(quaternion q) {
    float a = q[0], b = q[1], c = q[2], d = q[3];
    float norm = sqrt(a*a + b*b + c*c + d*d);
    q[0] /= norm;
    q[1] /= norm;
    q[2] /= norm;
    q[3] /= norm;
}

static inline
void conjugate_quat(const quaternion q, quaternion dst) {
    float a = q[0], b = q[1], c = q[2], d = q[3];
    dst[0] =  a;
    dst[1] = -b;
    dst[2] = -c;
    dst[3] = -d;
}

/// calculates q p q⁻¹ 
static inline
void conjugate_by( const quaternion q, const quaternion p,
                   quaternion dst )
{
    /// fuck optimize
    mul_quat(q, p, dst);

    quaternion tmp; /// fuck fuck  no need for tmp!
    conjugate_quat(q, tmp); /// fuck! only for unit quats
    mul_quat(dst, tmp, dst);
}

/// calculates q p q⁻¹ , p = {0, v}
static inline
void quat_rot_vec( const quaternion q, const vec3 v,
                   vec3 dst )
{
    mul_quat_veq_quat(q, v, dst);

    /// fuck optimize
    quaternion tmp; /// fuck fuck  no need for tmp!
    conjugate_quat(q, tmp); /// fuck! only for unit quats
    dbg("quat_rot_vec     q    "); printvec4r(q); endl;
    dbg("quat_rot_vec     v    "); printvec3r(v); endl;
    dbg("quat_rot_vec     dst  "); printvec4r(dst); endl;
    mul_quat_quat_vec(dst, tmp, dst);
}

/// fuck temporary, quat_rot_vec ist the right one. remove
static inline
void quat_rot_vec_quat( const quaternion q, const vec3 v,
                        quaternion dst )
{
    mul_quat_veq_quat(q, v, dst);

    /// fuck optimize
    quaternion tmp; /// fuck fuck  no need for tmp!
    conjugate_quat(q, tmp); /// fuck! only for unit quats
    dbg("quat_rot_vec_quat q   "); printvec4r(q); endl;
    dbg("quat_rot_vec_quat v   "); printvec3r(v); endl;
    dbg("quat_rot_vec_quat dst "); printvec4r(dst); endl;
    mul_quat(dst, tmp, dst);
}

/// expects unit quaternion
static inline
void __quatrot_mat4(const quaternion q, mat4 m, mat4 dst) {
    ///q p q⁻¹ 
    quaternion tmp;
    quaternion tmp2; /// fuck need the tmp?
///// fuck optimize 
    for (int j=0; j<3; ++j) {
        tmp[0] = 0; /// fuck no! we should operate on the column vectors
        tmp[1] = m[j][0];
        tmp[2] = m[j][1];
        tmp[3] = m[j][2];
        conjugate_by(q, tmp, tmp2);
        dst[j][0] = tmp2[1];
        dst[j][1] = tmp2[2];
        dst[j][2] = tmp2[3];
    }
}

/// expects unit quaternion
static inline
void quatrot_mat4(const quaternion q, mat4 m, mat4 dst) {
    quaternion tmp;
    quaternion tmp2; /// fuck need the tmp?
///// fuck optimize 
    for (int j=0; j<3; ++j) {
        dbg("%d\n", j);
//         quat_rot_vec_quat(q, m[j], tmp2);

        quat_rot_vec(q, m[j], tmp);

//         dst[j][0] = tmp2[1];
//         dst[j][1] = tmp2[2];
//         dst[j][2] = tmp2[3];

        dst[j][0] = tmp[0];
        dst[j][1] = tmp[1];
        dst[j][2] = tmp[2];

//         quat_rot_vec(q, m[j], dst[j]);
//         printvec4r(dst[j]); endl;
//         printvec3r(tmp); endl;
    }
}

/// expects unit quaternion
static inline
void _quatrot_mat4(const quaternion q, mat4 m, mat4 dst) {
///// fuck optimize 
    vec3 tmp;
    for (int j=0; j<3; ++j) {
        ///q p q⁻¹  on every column
        quat_rot_vec(q, m[j], dst[j]);
//         quat_rot_vec(q, m[j], tmp);
//         dst[j][0] = tmp[0];
//         dst[j][1] = tmp[1];
//         dst[j][2] = tmp[2];
    }
}

static
void load_id4(mat4 m) {
    mat4 tmp = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, };
    cpmat4(tmp, m);
}

static inline
void mul_v4s(const vec4 v, float s, vec4 dst) {
    for (int j=4; j--;) *dst++ = *(v++) * s;
}

static inline
void mulgleich_v4_in(const float s, vec4 dst) {
    dst[0] *= s; 
    dst[1] *= s; 
    dst[2] *= s; 
    dst[3] *= s; 
}

static inline
void add_v4(const vec4 v, const vec4 w, vec4 dst) {
    for (int i=0; i<4;++i)
        dst[i] = v[i] + w[i];
}

//// attention: this was written in row-first index notation.
//// To account for column-first convention here, function arguments
//// are switched
static inline
void mul_m44__(mat4 n, mat4 m, mat4 dst)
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

//// fuck this is wrong!
static
void translate_m4(mat4 m, vec3 v) {
    m[4][0] = v[0];
    m[4][1] = v[1];
    m[4][2] = v[2];
}

static
void load_translation(const vec3 v, mat4 dst) { //NOLINT
    mat4 m = _mat4(                                         \
                       1.0f,    0.0f,    0.0f,    v[0],     \
                       0.0f,    1.0f,    0.0f,    v[1],     \
                       0.0f,    0.0f,    1.0f,    v[2],     \
                       0.0f,    0.0f,    0.0f,    1.0f      \
                  );
    cpmat4(m, dst);
}

#define translation_matrix(v, m) {mat4 m; load_translation(m)};

static
inline void translate(const vec3 v, mat4 dst) {
    cpvec3(v, dst[3]);
}

static
void load_perspective( float aspect_ratio,
                       float clip_near, float clip_far,
                       mat4 dst )
{
    float fov = quarterpi;
    float xx  = 1/tanf(fov * 0.5f)* 1.0f;
    float yy  = 1/tanf(fov * 0.5f)* aspect_ratio;

    const float f = clip_far; const float n = clip_near;
    float _dfn = 1/(f-n);

    mat4 m = _mat4(                                             \
                         xx ,     0.0f,     0.0f,     0.0f,     \
                        0.0f,      yy ,     0.0f,     0.0f,     \
                        0.0f,     0.0f,    f*_dfn ,-f*n*_dfn,   \
                        0.0f,     0.0f,     1.0f,     0.0f      \
                  );
    cpmat4(m, dst);
}

/// fuck optimize, fuck unsafe for mul(a, b, a)
static inline
void mul_m44(const mat4 m, const mat4 n, mat4 dst) {
    //// with index column first, we have:
    /// (A⋅B)₀ = (A⋅B)⋅e₀ =  A⋅(B⋅e₀) = A⋅B₀ =  A₀b₀₀ + A₁b₀₁ + A₂b₀₂ + A₃b₀₃  
    vec4 tmp;
    for (int j=0;j<4;++j) {
        int i=0;
        mul_v4s(m[i], n[j][i], dst[j]);
        for (i=1;i<4;++i) {
            mul_v4s(m[i], n[j][i], tmp);
            add_v4(dst[j], tmp , dst[j]);
        }
    }
}

static void load_zero4(mat4 m) {
    memset(m, 0, 16*sizeof(float));
}

#pragma GCC diagnostic pop
