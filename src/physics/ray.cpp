
#include "physics/ray.h"

Ray::Ray(const DVec3& rayOrigin, const Vec3& rayDirection)
    : origin(rayOrigin) {
    if (rayDirection.Length() > 0.0f) {
        direction = rayDirection.Normalize();
    }
}

DVec3 Ray::GetPoint(double distance) const {
    return {
        origin.x + static_cast<double>(direction.x) * distance,
        origin.y + static_cast<double>(direction.y) * distance,
        origin.z + static_cast<double>(direction.z) * distance
    };
}
