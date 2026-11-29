#pragma once

#include "render/chunk_mesh.h"
#include "world/world.h"

#include <memory>
#include <unordered_map>

class WorldRenderer {
private:
    std::unordered_map<
        ChunkPosition,
        std::unique_ptr<ChunkMesh>,
        ChunkPositionHash
    > meshes;

public:
    void Build(World& world);
    void Update(World& world);

    void Render() const;
    void Destroy();
};