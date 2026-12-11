#include "math/vec3.h"
#include <cmath>

Vec3 Vec3::operator+(const Vec3& other) const {
    return {
        x + other.x,
        y + other.y,
        z + other.z
    };
}

Vec3 Vec3::operator-(const Vec3& other) const {
    return {
        x - other.x,
        y - other.y,
        z - other.z
    };
}

Vec3 Vec3::operator*(float value) const {
    return {
        x * value,
        y * value,
        z * value
    };
}

float Vec3::Length() const {
    return std::sqrt(x*x + y*y + z*z);
}

Vec3 Vec3::Normalize() const {
    float length = Length();

    if (length == 0.0f)
        return {};

    return {
        x / length,
        y / length,
        z / length
    };
}

float Vec3::Dot(const Vec3& a, const Vec3& b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

Vec3 Vec3::Cross(const Vec3& a, const Vec3& b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    };
}