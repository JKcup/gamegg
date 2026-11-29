#pragma once

#include "render/mesh_generator.h"

#include <glad/gl.h>

class ChunkMesh {
private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

    GLsizei indexCount = 0;

public:
    ChunkMesh() = default;
    ~ChunkMesh();

    ChunkMesh(const ChunkMesh&) = delete;
    ChunkMesh& operator=(const ChunkMesh&) = delete;

    void Upload(const MeshData& data);
    void Render() const;
    void Destroy();
};