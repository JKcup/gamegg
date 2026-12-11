
#pragma once

#include "render/mesh_generator.h"
#include "render/mesh_buffer.h"

#include <cstddef>

class ChunkMesh {
private:
    MeshBuffer buffer;

    GLsizei indexCount = 0;
    std::size_t vertexCount = 0;

public:
    ChunkMesh() = default;
    ~ChunkMesh();

    ChunkMesh(const ChunkMesh&) = delete;
    ChunkMesh& operator=(const ChunkMesh&) = delete;

    ChunkMesh(ChunkMesh&&) = delete;
    ChunkMesh& operator=(ChunkMesh&&) = delete;

    void Upload(const MeshData& data);
    void Render() const;
    void Destroy();

    std::size_t GetVertexCount() const {
        return vertexCount;
    }

    std::size_t GetIndexCount() const {
        return static_cast<std::size_t>(indexCount);
    }
};
