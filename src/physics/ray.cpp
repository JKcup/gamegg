
#include "physics/ray.h"

Ray::Ray(const Vec3& rayOrigin, const Vec3& rayDirection)
    : origin(rayOrigin) {
    if (rayDirection.Length() > 0.0f)
        direction = rayDirection.Normalize();
}

Vec3 Ray::GetPoint(float distance) const {
    return origin + direction * distance;
}
