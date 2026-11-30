#include "render/chunk_mesh.h"

#include <cstddef>

ChunkMesh::~ChunkMesh() {
    Destroy();
}

void ChunkMesh::Upload(const MeshData& data) {
    Destroy();

    if (data.vertices.empty() || data.indices.empty()) {
        return;
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            data.vertices.size() * sizeof(ChunkVertex)
        ),
        data.vertices.data(),
        GL_STATIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            data.indices.size() * sizeof(uint32_t)
        ),
        data.indices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        reinterpret_cast<void*>(offsetof(ChunkVertex, x))
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        reinterpret_cast<void*>(offsetof(ChunkVertex, r))
    );
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        2,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ChunkVertex),
        reinterpret_cast<void*>(offsetof(ChunkVertex, u))
    );

    glEnableVertexAttribArray(2);

    indexCount = static_cast<GLsizei>(data.indices.size());

    glBindVertexArray(0);
}

void ChunkMesh::Render() const {
    if (VAO == 0 || indexCount == 0) {
        return;
    }

    glBindVertexArray(VAO);
    glDrawElements(
        GL_TRIANGLES,
        indexCount,
        GL_UNSIGNED_INT,
        nullptr
    );
}

void ChunkMesh::Destroy() {
    if (EBO != 0) {
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }

    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    indexCount = 0;
}