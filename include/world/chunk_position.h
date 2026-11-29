#pragma once

#include <cstddef>
#include <functional>

struct ChunkPosition {
    int x = 0;
    int y = 0;
    int z = 0;

    bool operator==(const ChunkPosition& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct ChunkPositionHash {
    std::size_t operator()(const ChunkPosition& pos) const {
        std::size_t h1 = std::hash<int>{}(pos.x);
        std::size_t h2 = std::hash<int>{}(pos.y);
        std::size_t h3 = std::hash<int>{}(pos.z);

        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};