
#include "physics/aabb.h"

AABB::AABB(const Vec3& min, const Vec3& max)
    : min(min), max(max) {
}

bool AABB::Intersects(const AABB& other) const {
    return (
        min.x < other.max.x &&
        max.x > other.min.x &&

        min.y < other.max.y &&
        max.y > other.min.y &&

        min.z < other.max.z &&
        max.z > other.min.z
    );
}
