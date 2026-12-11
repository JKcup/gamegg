
#pragma once

#include <glad/gl.h>

#include <cstddef>

class MeshBuffer {
private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

public:
    MeshBuffer() = default;
    ~MeshBuffer();

    MeshBuffer(const MeshBuffer&) = delete;
    MeshBuffer& operator=(const MeshBuffer&) = delete;

    MeshBuffer(MeshBuffer&&) = delete;
    MeshBuffer& operator=(MeshBuffer&&) = delete;

    bool Create();

    void UploadVertices(
        const void* data,
        std::size_t size,
        GLenum usage = GL_STATIC_DRAW
    );

    void UploadIndices(
        const void* data,
        std::size_t size,
        GLenum usage = GL_STATIC_DRAW
    );

    void SetAttribute(
        GLuint index,
        GLint size,
        GLenum type,
        GLboolean normalized,
        GLsizei stride,
        std::size_t offset
    );

    void Bind() const;
    static void Unbind();

    void DrawIndexed(
        GLsizei count,
        GLenum type = GL_UNSIGNED_INT
    ) const;

    void Destroy();

    bool IsCreated() const {
        return VAO != 0;
    }
    void UpdateVertices(const void* data, std::size_t size);
    void DrawArrays(GLenum mode, GLint first, GLsizei count) const;
};
