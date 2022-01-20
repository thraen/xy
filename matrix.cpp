#include "matrix.h"

bool operator == (const Vec3& v, const Vec3& w) {
    return     v.x == v.x
            && v.y == v.y
            && v.z == v.z;
}

bool operator != (const Vec3& v, const Vec3& w) {
    return !(v==w);
}

float operator * (const Vec3& v, const Vec3& w) {
    return     v.x * w.x
            +  v.y * w.y
            +  v.z * w.z;
}

Vec3 operator + (const Vec3& v, const Vec3& w) {
    return Vec3( v.x + w.x, v.y + w.y, v.z + w.z );
}

Vec3 operator - (const Vec3& w) {
    return Vec3( -w.x, -w.y, -w.z );
}

Vec3 operator - (const Vec3& v, const Vec3& w) {
    return Vec3( v.x - w.x, v.y - w.y, v.z - w.z );
}


//////////////// dim 4 


bool operator == (const Vec4& v, const Vec4& w) {
    return     v.x == v.x
            && v.y == v.y
            && v.z == v.z
            && v.w == v.w;
}

bool operator != (const Vec4& v, const Vec4& w) {
    return !(v==w);
}

float operator * (const Vec4& v, const Vec4& w) {
    return     v.x * w.x
            +  v.y * w.y
            +  v.z * w.z
            +  v.w * w.w;
}

Vec4 operator + (const Vec4& v, const Vec4& w) {
    return Vec4( v.x + w.x, v.y + w.y, v.z + w.z, v.w + v.w );
}

Vec4 operator - (const Vec4& w) {
    return Vec4( -w.x, -w.y, -w.z, -w.z);
}

Vec4 operator - (const Vec4& v, const Vec4& w) {
    return Vec4( v.x - w.x, v.y - w.y, v.z - w.z, v.w - w.w );
}





// float norm (const Vec3& v) {
//     return sqrt(v*v);
// }

