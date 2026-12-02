
#include "render/mesh_buffer.h"

MeshBuffer::~MeshBuffer() {
    Destroy();
}

bool MeshBuffer::Create() {
    Destroy();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    if (VAO == 0 || VBO == 0 || EBO == 0) {
        Destroy();
        return false;
    }

    return true;
}

void MeshBuffer::UploadVertices(
    const void* data,
    std::size_t size,
    GLenum usage
) {
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(size),
        data,
        usage
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void MeshBuffer::UploadIndices(
    const void* data,
    std::size_t size,
    GLenum usage
) {
    glBindVertexArray(VAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(size),
        data,
        usage
    );

    glBindVertexArray(0);
}

void MeshBuffer::SetAttribute(
    GLuint index,
    GLint size,
    GLenum type,
    GLboolean normalized,
    GLsizei stride,
    std::size_t offset
) {
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glVertexAttribPointer(
        index,
        size,
        type,
        normalized,
        stride,
        reinterpret_cast<void*>(offset)
    );

    glEnableVertexAttribArray(index);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void MeshBuffer::Bind() const {
    glBindVertexArray(VAO);
}

void MeshBuffer::Unbind() {
    glBindVertexArray(0);
}

void MeshBuffer::DrawIndexed(
    GLsizei count,
    GLenum type
) const {
    glDrawElements(
        GL_TRIANGLES,
        count,
        type,
        nullptr
    );
}

void MeshBuffer::Destroy() {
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
}

void MeshBuffer::UpdateVertices(
    const void* data,
    std::size_t size
) {
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(size),
        data
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void MeshBuffer::DrawArrays(
    GLenum mode,
    GLint first,
    GLsizei count
) const {
    glDrawArrays(mode, first, count);
}