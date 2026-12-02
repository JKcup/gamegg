
#pragma once

#include "physics/ray.h"
#include "math/vec3.h"
#include "world/world.h"

struct RaycastResult {
    bool hit = false;

    Vec3 blockPosition{};
    Vec3 previousPosition{};
    Vec3 normal{};

    float distance = 0.0f;

    Block block{};
};

class Raycast {
public:
    static RaycastResult Cast(
        const World& world,
        const Ray& ray,
        float maxDistance
    );
};
