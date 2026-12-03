
#pragma once

#include "render/chunk_mesh.h"
#include "world/world.h"
#include "world/block_registry.h"
#include "math/DVec3.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>

struct WorldRendererStats {
    std::size_t worldChunkCount = 0;
    std::size_t gpuMeshCount = 0;

    std::size_t vertexCount = 0;
    std::size_t indexCount = 0;

    std::size_t rebuiltMeshesThisFrame = 0;
    std::uint64_t totalMeshRebuilds = 0;

    double meshGenerationTimeMs = 0.0;
    double meshUploadTimeMs = 0.0;
    double meshBuildTimeMs = 0.0;
};

class WorldRenderer {
private:
    std::unordered_map<
        ChunkPosition,
        std::unique_ptr<ChunkMesh>,
        ChunkPositionHash
    > meshes;

    const BlockRegistry* registry = nullptr;

    WorldRendererStats stats;

    void RefreshCounts(const World& world);

public:
    void Build(World& world, const BlockRegistry& blockRegistry);
    void Update(World& world);

    void Render(
        const DVec3& cameraPosition,
        GLint chunkOffsetLocation
    ) const;

    void Destroy();

    const WorldRendererStats& GetStats() const {
        return stats;
    }
};
