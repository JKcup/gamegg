#include "math/DVec3.h"
#include <cmath>

DVec3 DVec3::operator+(const DVec3& other) const {
    return {
        x + other.x,
        y + other.y,
        z + other.z
    };
}

DVec3 DVec3::operator-(const DVec3& other) const {
    return {
        x - other.x,
        y - other.y,
        z - other.z
    };
}

DVec3 DVec3::operator*(double value) const {
    return {
        x * value,
        y * value,
        z * value
    };
}

double DVec3::Length() const {
    return std::sqrt(x*x + y*y + z*z);
}

DVec3 DVec3::Normalize() const {
    double length = Length();

    if (length == 0.0)
        return {};

    return {
        x / length,
        y / length,
        z / length
    };
}

double DVec3::Dot(const DVec3& a, const DVec3& b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

DVec3 DVec3::Cross(const DVec3& a, const DVec3& b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    };
}