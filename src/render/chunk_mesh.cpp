
#include "render/chunk_mesh.h"

#include <cstddef>
#include <cstdint>

ChunkMesh::~ChunkMesh() {
    Destroy();
}

void ChunkMesh::Upload(const MeshData& data) {
    Destroy();

    if (data.vertices.empty() || data.indices.empty()) {
        return;
    }

    if (!buffer.Create()) {
        return;
    }

    buffer.UploadVertices(
        data.vertices.data(),
        data.vertices.size() * sizeof(ChunkVertex)
    );

    buffer.UploadIndices(
        data.indices.data(),
        data.indices.size() * sizeof(uint32_t)
    );

    // Position
    buffer.SetAttribute(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        offsetof(ChunkVertex, x)
    );

    // Color
    buffer.SetAttribute(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        offsetof(ChunkVertex, r)
    );

    // UV
    buffer.SetAttribute(
        2,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        offsetof(ChunkVertex, u)
    );

    indexCount = static_cast<GLsizei>(
        data.indices.size()
    );

    vertexCount = data.vertices.size();
}

void ChunkMesh::Render() const {
    if (!buffer.IsCreated() || indexCount == 0) {
        return;
    }

    buffer.Bind();
    buffer.DrawIndexed(indexCount);
    MeshBuffer::Unbind();
}

void ChunkMesh::Destroy() {
    buffer.Destroy();

    indexCount = 0;
    vertexCount = 0;
}
