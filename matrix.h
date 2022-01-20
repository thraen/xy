#ifndef THRAEN_MATRIX_H
#define THRAEN_MATRIX_H

// #ifdef DEBUG
//     #include <assert.h>
// #endif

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


///////////////// dim 4

struct Vec4 {
    float x, y, z, w;

    Vec4(float x0, float y0, float z0, float w0)
        : x(x0), y(y0), z(z0), w(w0)
    {};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
    float& operator[](int i) {
        // 		assert(i >= 0 && i < 4);
        switch(i) {
        case(0): return x;
        case(1): return y;
        case(2): return z;
        case(3): return w;
        }
    }

    const float& operator[](int i) const {
        // 		assert(i >= 0 && i < 4);
        switch(i) {
        case(0): return x;
        case(1): return y;
        case(2): return z;
        case(3): return w;
        }
    }
#pragma GCC diagnostic pop
};

bool operator == (const Vec4& v, const Vec4& w);
bool operator != (const Vec4& v, const Vec4& w);

Vec4 operator + (const Vec4& v, const Vec4& w);
Vec4 operator - (const Vec4& v, const Vec4& w);
Vec4 operator - (const Vec4& v);

float operator * (const Vec4& v, const Vec4& w);

float norm (const Vec4& v);


struct M4x4 {
    Vec4 row[4];
    M4x4()
        : row {  Vec4( 1, 0, 0, 0 ), 
                 Vec4( 0, 1, 0, 0 ), 
                 Vec4( 0, 0, 1, 0 ), 
                 Vec4( 0, 0, 0, 1 ),  }
    {};

    Vec4& operator[](int i) {
        return row[i];
    }

    const Vec4& operator[](int i) const {
        return row[i];
    }

};

#endif
