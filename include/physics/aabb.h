
#pragma once

#include "math/vec3.h"

struct AABB {
    Vec3 min{};
    Vec3 max{};

    AABB() = default;

    AABB(const Vec3& min, const Vec3& max);

    bool Intersects(const AABB& other) const;
};
