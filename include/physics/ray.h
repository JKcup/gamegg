
#pragma once

#include "math/vec3.h"

struct Ray {
    Vec3 origin{};
    Vec3 direction{};

    Ray() = default;

    Ray(const Vec3& origin, const Vec3& direction);

    Vec3 GetPoint(float distance) const;
};
