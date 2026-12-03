
#pragma once

#include "physics/ray.h"
#include "world/world.h"

struct RaycastResult {
    bool hit = false;

    DVec3 blockPosition{};
    DVec3 previousPosition{};
    Vec3 normal{};

    double distance = 0.0;

    Block block{};
};

class Raycast {
public:
    static RaycastResult Cast(
        const World& world,
        const Ray& ray,
        double maxDistance
    );
};
