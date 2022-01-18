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
    return Vec3( - w.x, - w.y, - w.z );
}

Vec3 operator - (const Vec3& v, const Vec3& w) {
    return Vec3( v.x - w.x, v.y - w.y, v.z - w.z );
}

// float norm (const Vec3& v) {
//     return sqrt(v*v);
// }

