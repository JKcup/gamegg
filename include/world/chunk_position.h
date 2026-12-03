
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

struct ChunkPosition {
    std::int64_t x = 0;
    std::int64_t y = 0;
    std::int64_t z = 0;

    bool operator==(const ChunkPosition& other) const {
        return x == other.x &&
               y == other.y &&
               z == other.z;
    }
};

struct ChunkPositionHash {
    std::size_t operator()(const ChunkPosition& pos) const {
        const std::size_t h1 =
            std::hash<std::int64_t>{}(pos.x);

        const std::size_t h2 =
            std::hash<std::int64_t>{}(pos.y);

        const std::size_t h3 =
            std::hash<std::int64_t>{}(pos.z);

        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};
