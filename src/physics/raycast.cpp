
#include "physics/raycast.h"

#include <cmath>
#include <limits>

RaycastResult Raycast::Cast(
    const World& world,
    const Ray& ray,
    float maxDistance
) {
    RaycastResult result{};

    if (maxDistance < 0.0f)
        return result;

    const Vec3& origin = ray.origin;
    const Vec3& direction = ray.direction;

    if (direction.Length() <= 0.0f)
        return result;

    int x = static_cast<int>(std::floor(origin.x));
    int y = static_cast<int>(std::floor(origin.y));
    int z = static_cast<int>(std::floor(origin.z));

    // Проверяем блок, внутри которого начинается луч.
    Block currentBlock = world.GetBlock(x, y, z);

    if (!currentBlock.IsAir()) {
        result.hit = true;
        result.blockPosition = {
            static_cast<float>(x),
            static_cast<float>(y),
            static_cast<float>(z)
        };
        result.previousPosition = result.blockPosition;
        result.distance = 0.0f;
        result.block = currentBlock;

        return result;
    }

    const int stepX = direction.x > 0.0f ? 1 :
                      direction.x < 0.0f ? -1 : 0;

    const int stepY = direction.y > 0.0f ? 1 :
                      direction.y < 0.0f ? -1 : 0;

    const int stepZ = direction.z > 0.0f ? 1 :
                      direction.z < 0.0f ? -1 : 0;

    const float infinity = std::numeric_limits<float>::infinity();

    const float deltaX = stepX != 0
        ? std::abs(1.0f / direction.x)
        : infinity;

    const float deltaY = stepY != 0
        ? std::abs(1.0f / direction.y)
        : infinity;

    const float deltaZ = stepZ != 0
        ? std::abs(1.0f / direction.z)
        : infinity;

    float maxX = infinity;
    float maxY = infinity;
    float maxZ = infinity;

    if (stepX > 0)
        maxX = (static_cast<float>(x + 1) - origin.x) * deltaX;
    else if (stepX < 0)
        maxX = (origin.x - static_cast<float>(x)) * deltaX;

    if (stepY > 0)
        maxY = (static_cast<float>(y + 1) - origin.y) * deltaY;
    else if (stepY < 0)
        maxY = (origin.y - static_cast<float>(y)) * deltaY;

    if (stepZ > 0)
        maxZ = (static_cast<float>(z + 1) - origin.z) * deltaZ;
    else if (stepZ < 0)
        maxZ = (origin.z - static_cast<float>(z)) * deltaZ;

    while (true) {
        const int previousX = x;
        const int previousY = y;
        const int previousZ = z;

        float distance = 0.0f;
        Vec3 normal{};

        if (maxX <= maxY && maxX <= maxZ) {
            distance = maxX;
            maxX += deltaX;
            x += stepX;
            normal.x = static_cast<float>(-stepX);
        }
        else if (maxY <= maxZ) {
            distance = maxY;
            maxY += deltaY;
            y += stepY;
            normal.y = static_cast<float>(-stepY);
        }
        else {
            distance = maxZ;
            maxZ += deltaZ;
            z += stepZ;
            normal.z = static_cast<float>(-stepZ);
        }

        if (distance > maxDistance)
            break;

        currentBlock = world.GetBlock(x, y, z);

        if (!currentBlock.IsAir()) {
            result.hit = true;

            result.blockPosition = {
                static_cast<float>(x),
                static_cast<float>(y),
                static_cast<float>(z)
            };

            result.previousPosition = {
                static_cast<float>(previousX),
                static_cast<float>(previousY),
                static_cast<float>(previousZ)
            };

            result.normal = normal;
            result.distance = distance;
            result.block = currentBlock;

            return result;
        }
    }

    return result;
}
