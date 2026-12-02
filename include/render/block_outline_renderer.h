#pragma once

#include "physics/raycast.h"
#include "math/mat4.h"
#include "render/mesh_buffer.h"

class BlockOutlineRenderer {
private:
    MeshBuffer buffer;

public:
    bool Initialize();

    void Render(
        GLuint shaderProgram,
        const Mat4& view,
        const Mat4& projection,
        const RaycastResult& result
    );

    void Destroy();
};