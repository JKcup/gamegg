
#include "render/block_outline_renderer.h"
#include "render/render_state.h"

#include <array>
#include <cstddef>

bool BlockOutlineRenderer::Initialize() {
    if (!buffer.Create()) {
        return false;
    }

    buffer.UploadVertices(
        nullptr,
        sizeof(float) * 72,
        GL_DYNAMIC_DRAW
    );

    buffer.SetAttribute(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        0
    );

    return true;
}

void BlockOutlineRenderer::Render(
    GLuint shaderProgram,
    const Mat4& view,
    const Mat4& projection,
    const RaycastResult& result,
    const DVec3& cameraPosition
) {
    if (!result.hit || !buffer.IsCreated()) {
        return;
    }

    constexpr float offset = 0.002f;

    const float x = static_cast<float>(result.blockPosition.x - cameraPosition.x) - offset;

    const float y = static_cast<float>(result.blockPosition.y - cameraPosition.y) - offset;

    const float z = static_cast<float>(result.blockPosition.z - cameraPosition.z) - offset;

    const float x1 = x + 1.0f + offset * 2.0f;
    const float y1 = y + 1.0f + offset * 2.0f;
    const float z1 = z + 1.0f + offset * 2.0f;

    const std::array<float, 72> vertices = {
        // Нижняя грань
        x,  y,  z,   x1, y,  z,
        x1, y,  z,   x1, y,  z1,
        x1, y,  z1,  x,  y,  z1,
        x,  y,  z1,  x,  y,  z,

        // Верхняя грань
        x,  y1, z,   x1, y1, z,
        x1, y1, z,   x1, y1, z1,
        x1, y1, z1,  x,  y1, z1,
        x,  y1, z1,  x,  y1, z,

        // Вертикальные рёбра
        x,  y,  z,   x,  y1, z,
        x1, y,  z,   x1, y1, z,
        x1, y,  z1,  x1, y1, z1,
        x,  y,  z1,  x,  y1, z1
    };

    glUseProgram(shaderProgram);

    const GLint viewLocation =
        glGetUniformLocation(shaderProgram, "view");

    const GLint projectionLocation =
        glGetUniformLocation(shaderProgram, "projection");

    const GLint chunkOffsetLocation =
        glGetUniformLocation(shaderProgram, "chunkOffset");

    const GLint useOverrideColorLocation =
        glGetUniformLocation(shaderProgram, "useOverrideColor");

    const GLint overrideColorLocation =
        glGetUniformLocation(shaderProgram, "overrideColor");

    glUniformMatrix4fv(
        viewLocation,
        1,
        GL_TRUE,
        view.data.data()
    );

    glUniformMatrix4fv(
        projectionLocation,
        1,
        GL_TRUE,
        projection.data.data()
    );

    // Контур уже находится в координатах относительно камеры.
    glUniform3f(
        chunkOffsetLocation,
        0.0f, 0.0f, 0.0f
    );

    glUniform1i(useOverrideColorLocation, GL_TRUE);

    glUniform4f(
        overrideColorLocation,
        1.0f, 0.0f, 0.0f, 1.0f
    );

    buffer.UpdateVertices(
        vertices.data(),
        sizeof(vertices)
    );

    buffer.Bind();

    RenderState::SetDepthWrite(false);

    glLineWidth(2.0f);
    buffer.DrawArrays(GL_LINES, 0, 24);
    glLineWidth(1.0f);

    RenderState::SetDepthWrite(true);

    MeshBuffer::Unbind();

    glUniform1i(useOverrideColorLocation, GL_FALSE);
}

void BlockOutlineRenderer::Destroy() {
    buffer.Destroy();
}
