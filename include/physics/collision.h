
#pragma once

#include "physics/aabb.h"

class Collision {
public:
    static bool CheckAABB(
        const AABB& a,
        const AABB& b
    );
};
