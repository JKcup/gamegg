
#include "physics/collision_response.h"

bool CollisionResponse::ResolveAABB(
    const AABB& moving,
    const AABB& other,
    Vec3& correction
) {
    correction = {};

    if (!moving.Intersects(other)) {
        return false;
    }

    const float overlapX =
        (moving.max.x < other.max.x ? moving.max.x : other.max.x) -
        (moving.min.x > other.min.x ? moving.min.x : other.min.x);

    const float overlapY =
        (moving.max.y < other.max.y ? moving.max.y : other.max.y) -
        (moving.min.y > other.min.y ? moving.min.y : other.min.y);

    const float overlapZ =
        (moving.max.z < other.max.z ? moving.max.z : other.max.z) -
        (moving.min.z > other.min.z ? moving.min.z : other.min.z);

    const float centerX =
        (moving.min.x + moving.max.x) * 0.5f;
    const float otherCenterX =
        (other.min.x + other.max.x) * 0.5f;

    const float centerY =
        (moving.min.y + moving.max.y) * 0.5f;
    const float otherCenterY =
        (other.min.y + other.max.y) * 0.5f;

    const float centerZ =
        (moving.min.z + moving.max.z) * 0.5f;
    const float otherCenterZ =
        (other.min.z + other.max.z) * 0.5f;

    if (overlapX <= overlapY && overlapX <= overlapZ) {
        correction.x = centerX < otherCenterX
            ? -overlapX
            : overlapX;
    }
    else if (overlapY <= overlapZ) {
        correction.y = centerY < otherCenterY
            ? -overlapY
            : overlapY;
    }
    else {
        correction.z = centerZ < otherCenterZ
            ? -overlapZ
            : overlapZ;
    }

    return true;
}
