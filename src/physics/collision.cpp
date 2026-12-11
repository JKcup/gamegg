
#include "physics/collision.h"

bool Collision::CheckAABB(
    const AABB& a,
    const AABB& b
) {
    return a.Intersects(b);
}
