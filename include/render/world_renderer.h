#pragma once

#include "render/chunk_mesh.h"
#include "world/world.h"
#include "world/block_registry.h"

#include <memory>
#include <unordered_map>

class WorldRenderer {
private:
    std::unordered_map<
        ChunkPosition,
        std::unique_ptr<ChunkMesh>,
        ChunkPositionHash
    > meshes;

    const BlockRegistry* registry = nullptr;

public:
    void Build(World& world, const BlockRegistry& blockRegistry);
    void Update(World& world);

    void Render() const;
    void Destroy();
};