#ifndef THRAEN_MATRIX_H
#define THRAEN_MATRIX_H

struct Vec3 {
    float x, y, z;

    Vec3(float x0, float y0, float z0)
        : x(x0), y(y0), z(z0)
    {};

};

bool operator == (const Vec3& v, const Vec3& w);
bool operator != (const Vec3& v, const Vec3& w);

Vec3 operator + (const Vec3& v, const Vec3& w);
Vec3 operator - (const Vec3& v, const Vec3& w);
Vec3 operator - (const Vec3& v);

float operator * (const Vec3& v, const Vec3& w);

float norm (const Vec3& v);

struct M3x3 {
    float 
        m11, m12, m13, 
        m21, m22, m23,
        m31, m32, m33; 
};

#endif
