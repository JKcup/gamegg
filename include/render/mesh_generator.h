#pragma once

#include "world/world.h"
#include "world/block_registry.h"

#include <cstdint>
#include <vector>

struct ChunkVertex {
    float x, y, z;
    float r, g, b;
    float u, v;
};

struct MeshData {
    std::vector<ChunkVertex> vertices;
    std::vector<uint32_t> indices;
};

class MeshGenerator {
public:
    static MeshData Generate(
        const World& world,
        const Chunk& chunk,
        const BlockRegistry& registry
    );
};