
#pragma once

#include "render/mesh_generator.h"

#include <glad/gl.h>

#include <cstddef>

class ChunkMesh {
private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

    GLsizei indexCount = 0;
    std::size_t vertexCount = 0;

public:
    ChunkMesh() = default;
    ~ChunkMesh();

    // Запрещаем копирование GPU-ресурсов.
    ChunkMesh(const ChunkMesh&) = delete;
    ChunkMesh& operator=(const ChunkMesh&) = delete;

    // Запрещаем перемещение без явной передачи владения GPU-ресурсами.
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
