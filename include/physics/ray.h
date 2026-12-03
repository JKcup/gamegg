
#pragma once

#include "math/DVec3.h"
#include "math/vec3.h"

struct Ray {
    DVec3 origin{};
    Vec3 direction{};

    Ray() = default;

    Ray(const DVec3& origin, const Vec3& direction);

    DVec3 GetPoint(double distance) const;
};
