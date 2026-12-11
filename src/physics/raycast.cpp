
#include "physics/raycast.h"

#include <cmath>
#include <cstdint>
#include <limits>

RaycastResult Raycast::Cast(
    const World& world,
    const Ray& ray,
    double maxDistance
) {
    RaycastResult result{};

    if (
        !std::isfinite(maxDistance) ||
        maxDistance < 0.0
    ) {
        return result;
    }

    const DVec3& origin = ray.origin;
    const Vec3& direction = ray.direction;

    if (
        !std::isfinite(origin.x) ||
        !std::isfinite(origin.y) ||
        !std::isfinite(origin.z) ||
        direction.Length() <= 0.0f
    ) {
        return result;
    }

    const double cellX = std::floor(origin.x);
    const double cellY = std::floor(origin.y);
    const double cellZ = std::floor(origin.z);

    constexpr double minCoordinate =
        static_cast<double>(std::numeric_limits<std::int64_t>::min());

    constexpr double maxCoordinate =
        static_cast<double>(std::numeric_limits<std::int64_t>::max());

    // Проверяем диапазон до преобразования в int64_t.
    // Верхняя граница исключительная, поскольку double
    // не представляет INT64_MAX точно.
    if (
        cellX < minCoordinate || cellX >= maxCoordinate ||
        cellY < minCoordinate || cellY >= maxCoordinate ||
        cellZ < minCoordinate || cellZ >= maxCoordinate
    ) {
        return result;
    }

    std::int64_t x = static_cast<std::int64_t>(cellX);
    std::int64_t y = static_cast<std::int64_t>(cellY);
    std::int64_t z = static_cast<std::int64_t>(cellZ);

    Block currentBlock = world.GetBlock(x, y, z);

    if (!currentBlock.IsAir()) {
        result.hit = true;

        result.blockPosition = {
            static_cast<double>(x),
            static_cast<double>(y),
            static_cast<double>(z)
        };

        result.previousPosition = result.blockPosition;
        result.distance = 0.0;
        result.block = currentBlock;

        return result;
    }

    const int stepX = direction.x > 0.0f ? 1 :
                      direction.x < 0.0f ? -1 : 0;

    const int stepY = direction.y > 0.0f ? 1 :
                      direction.y < 0.0f ? -1 : 0;

    const int stepZ = direction.z > 0.0f ? 1 :
                      direction.z < 0.0f ? -1 : 0;

    const double infinity =
        std::numeric_limits<double>::infinity();

    const double dx = direction.x;
    const double dy = direction.y;
    const double dz = direction.z;

    const double deltaX = stepX != 0
        ? std::abs(1.0 / dx)
        : infinity;

    const double deltaY = stepY != 0
        ? std::abs(1.0 / dy)
        : infinity;

    const double deltaZ = stepZ != 0
        ? std::abs(1.0 / dz)
        : infinity;

    double maxX = infinity;
    double maxY = infinity;
    double maxZ = infinity;

    if (stepX > 0)
        maxX = (static_cast<double>(x) + 1.0 - origin.x) * deltaX;
    else if (stepX < 0)
        maxX = (origin.x - static_cast<double>(x)) * deltaX;

    if (stepY > 0)
        maxY = (static_cast<double>(y) + 1.0 - origin.y) * deltaY;
    else if (stepY < 0)
        maxY = (origin.y - static_cast<double>(y)) * deltaY;

    if (stepZ > 0)
        maxZ = (static_cast<double>(z) + 1.0 - origin.z) * deltaZ;
    else if (stepZ < 0)
        maxZ = (origin.z - static_cast<double>(z)) * deltaZ;

    const auto canStep = [](
        std::int64_t coordinate,
        int step
    ) {
        if (step > 0)
            return coordinate < std::numeric_limits<std::int64_t>::max();

        if (step < 0)
            return coordinate > std::numeric_limits<std::int64_t>::min();

        return false;
    };

    while (true) {
        const std::int64_t previousX = x;
        const std::int64_t previousY = y;
        const std::int64_t previousZ = z;

        double distance = 0.0;
        Vec3 normal{};

        if (maxX <= maxY && maxX <= maxZ) {
            distance = maxX;

            if (!canStep(x, stepX))
                break;

            maxX += deltaX;
            x += stepX;
            normal.x = static_cast<float>(-stepX);
        }
        else if (maxY <= maxZ) {
            distance = maxY;

            if (!canStep(y, stepY))
                break;

            maxY += deltaY;
            y += stepY;
            normal.y = static_cast<float>(-stepY);
        }
        else {
            distance = maxZ;

            if (!canStep(z, stepZ))
                break;

            maxZ += deltaZ;
            z += stepZ;
            normal.z = static_cast<float>(-stepZ);
        }

        if (distance > maxDistance || !std::isfinite(distance))
            break;

        currentBlock = world.GetBlock(x, y, z);

        if (!currentBlock.IsAir()) {
            result.hit = true;

            result.blockPosition = {
                static_cast<double>(x),
                static_cast<double>(y),
                static_cast<double>(z)
            };

            result.previousPosition = {
                static_cast<double>(previousX),
                static_cast<double>(previousY),
                static_cast<double>(previousZ)
            };

            result.normal = normal;
            result.distance = distance;
            result.block = currentBlock;

            return result;
        }
    }

    return result;
}
