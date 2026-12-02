
#pragma once

#include "physics/aabb.h"

class CollisionResponse {
public:
    static bool ResolveAABB(
        const AABB& moving,
        const AABB& other,
        Vec3& correction
    );
};
