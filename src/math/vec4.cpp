#include "math/vec4.h"

Vec4 Vec4::operator+(const Vec4& other) const {
    return {
        x + other.x,
        y + other.y,
        z + other.z,
        w + other.w
    };
}

Vec4 Vec4::operator-(const Vec4& other) const {
    return {
        x - other.x,
        y - other.y,
        z - other.z,
        w - other.w
    };
}

Vec4 Vec4::operator*(float value) const {
    return {
        x * value,
        y * value,
        z * value,
        w * value
    };
}