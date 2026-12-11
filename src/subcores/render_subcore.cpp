#include "subcores/render_subcore.h"

#include "render/render_state.h"
#include "subcores/subcore_utils.h"

#include <glad/gl.h>

using gamegg::core::ErrorCode;
using subcore_utils::Fail;
using subcore_utils::Require;

bool RenderSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    window = Require<Window>(context, error, GetId(), "Window");
    blocks = Require<BlockResources>(
        context, error, GetId(), "BlockResources"
    );
    camera = Require<Camera>(context, error, GetId(), "Camera");
    raycastResult = Require<RaycastResult>(
        context, error, GetId(), "RaycastResult"
    );
    worldRenderer = Require<WorldRenderer>(
        context, error, GetId(), "WorldRenderer"
    );
    infoWindow = Require<InfoWindow>(
        context, error, GetId(), "InfoWindow"
    );

    if (!window || !blocks || !camera || !raycastResult ||
        !worldRenderer || !infoWindow) {
        return false;
    }

    if (!blockOutlineRenderer.Initialize()) {
        return Fail(error, ErrorCode::InitializationFailed, GetId(),
                    "Failed to initialize BlockOutlineRenderer");
    }

    outlineInitialized = true;

    return true;
}

void RenderSubcore::Update(const gamegg::core::UpdateContext&) {
    int width = 0;
    int height = 0;

    window->GetSizeInPixels(width, height);

    if (width <= 0 || height <= 0) {
        return;
    }

    glViewport(0, 0, width, height);

    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    // Camera matrices

    const Mat4 view = camera->GetRotationMatrix();

    const float aspectRatio =
        static_cast<float>(width) /
        static_cast<float>(height);

    const Mat4 projection =
        camera->GetProjectionMatrix(aspectRatio);

    // GPU uniforms

    blocks->shader.Use();

    const GLint chunkOffsetLocation =
        glGetUniformLocation(blocks->shader.ID, "chunkOffset");

    glUniformMatrix4fv(
        blocks->viewLocation,
        1,
        GL_TRUE,
        view.data.data()
    );

    glUniformMatrix4fv(
        blocks->projectionLocation,
        1,
        GL_TRUE,
        projection.data.data()
    );

    // Render world

    blocks->blockTexture->GetTexture().Bind(0);

    worldRenderer->Render(
        camera->GetPosition(),
        chunkOffsetLocation
    );

    // Render selected block outline

    blockOutlineRenderer.Render(
        blocks->shader.ID,
        view,
        projection,
        *raycastResult,
        camera->GetPosition()
    );

    // Render UI

    if (infoWindow->IsVisible()) {
        glViewport(0, 0, width, height);

        RenderState::DisableDepthTest();
        RenderState::SetDepthWrite(false);
        RenderState::EnableBlending();

        infoWindow->Render(width, height);

        RenderState::SetDepthWrite(true);
        RenderState::EnableDepthTest();
    }

    window->SwapBuffers();
}

void RenderSubcore::Shutdown(
    gamegg::core::SubcoreContext&
) noexcept {
    if (outlineInitialized) {
        blockOutlineRenderer.Destroy();
        outlineInitialized = false;
    }

    window = nullptr;
    blocks = nullptr;
    camera = nullptr;
    raycastResult = nullptr;
    worldRenderer = nullptr;
    infoWindow = nullptr;
}
