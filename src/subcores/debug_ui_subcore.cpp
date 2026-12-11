#include "subcores/debug_ui_subcore.h"

#include "config/config.h"
#include "subcores/subcore_utils.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>

using gamegg::core::ErrorCode;
using subcore_utils::Fail;
using subcore_utils::Require;

bool DebugUiSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    auto* config = Require<Config>(context, error, GetId(), "Config");
    auto* paths = Require<AppPaths>(context, error, GetId(), "AppPaths");
    input = Require<Input>(context, error, GetId(), "Input");
    control = Require<AppControl>(context, error, GetId(), "AppControl");
    raycastResult = Require<RaycastResult>(
        context, error, GetId(), "RaycastResult"
    );
    worldRenderer = Require<WorldRenderer>(
        context, error, GetId(), "WorldRenderer"
    );

    if (!config || !paths || !input || !control ||
        !raycastResult || !worldRenderer) {
        return false;
    }

    if (!infoWindow.Initialize(
        paths->ResolveAssetPath(
            config->GetResources().font
        ).u8string(),
        16
    )) {
        // Initialize может завершиться неудачно после
        // частичного создания ресурсов.

        infoWindow.Destroy();

        return Fail(error, ErrorCode::InitializationFailed, GetId(),
                    "Failed to initialize InfoWindow");
    }

    infoWindowInitialized = true;

    infoWindow.SetVisible(
        config->GetDebug().showInfoWindow
    );

    infoWindow.SetLines({
        "GamEgg Debug Information",
        "InfoWindow is working!",
        "Press F3 to toggle"
    });

    context.Services().Provide(infoWindow);

    return true;
}

void DebugUiSubcore::Update(const gamegg::core::UpdateContext& update) {
    // Toggle debug window

    if (input->GetKeyboard().WasKeyPressed(SDL_SCANCODE_F3)) {
        infoWindow.Toggle();

        std::cout << "InfoWindow: "
                  << (infoWindow.IsVisible() ? "ON" : "OFF")
                  << '\n';
    }

    UpdateDebugInfo(update.deltaTime);
}

void DebugUiSubcore::UpdateDebugInfo(float deltaTime) {
    if (!infoWindow.IsVisible()) {
        return;
    }

    debugUpdateTimer += deltaTime;

    if (debugUpdateTimer < 0.25f) {
        return;
    }

    debugUpdateTimer = 0.0f;

    const WorldRendererStats& stats =
        worldRenderer->GetStats();

    const RaycastResult& hit = *raycastResult;

    std::ostringstream fpsText;

    fpsText << std::fixed << std::setprecision(1)
            << "FPS: " << control->timer.GetFPS();

    std::ostringstream frameText;

    frameText << std::fixed << std::setprecision(2)
              << "Frame time: "
              << control->timer.GetFrameTimeMs() << " ms";

    std::ostringstream meshTimeText;

    meshTimeText << std::fixed << std::setprecision(3)
                 << "Mesh build time: "
                 << stats.meshBuildTimeMs << " ms";

    std::ostringstream raycastText;
    std::ostringstream blockPositionText;
    std::ostringstream previousPositionText;
    std::ostringstream normalText;

    if (hit.hit) {
        raycastText << std::fixed << std::setprecision(2)
                    << "Raycast: HIT ("
                    << hit.distance
                    << " blocks)";

        blockPositionText
            << "Block: "
            << static_cast<std::int64_t>(hit.blockPosition.x) << ", "
            << static_cast<std::int64_t>(hit.blockPosition.y) << ", "
            << static_cast<std::int64_t>(hit.blockPosition.z);

        previousPositionText
            << "Previous: "
            << static_cast<std::int64_t>(hit.previousPosition.x) << ", "
            << static_cast<std::int64_t>(hit.previousPosition.y) << ", "
            << static_cast<std::int64_t>(hit.previousPosition.z);

        normalText
            << "Normal: "
            << hit.normal.x << ", "
            << hit.normal.y << ", "
            << hit.normal.z;
    }
    else {
        raycastText << "Raycast: MISS";
        blockPositionText << "Block: none";
        previousPositionText << "Previous: none";
        normalText << "Normal: none";
    }

    infoWindow.SetLines({
        "GamEgg Debug Information",
        "------------------------",
        fpsText.str(),
        frameText.str(),
        "",
        "World chunks: " +
            std::to_string(stats.worldChunkCount),
        "GPU meshes: " +
            std::to_string(stats.gpuMeshCount),
        "Vertices: " +
            std::to_string(stats.vertexCount),
        "Indices: " +
            std::to_string(stats.indexCount),
        "",
        "Rebuilt this frame: " +
            std::to_string(stats.rebuiltMeshesThisFrame),
        "Total mesh rebuilds: " +
            std::to_string(stats.totalMeshRebuilds),
        meshTimeText.str(),
        "",
        "Raycast",
        raycastText.str(),
        blockPositionText.str(),
        previousPositionText.str(),
        normalText.str(),
        "F3 - Toggle debug window"
    });
}

void DebugUiSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<InfoWindow>();

    if (infoWindowInitialized) {
        infoWindow.Destroy();
        infoWindowInitialized = false;
    }

    input = nullptr;
    control = nullptr;
    raycastResult = nullptr;
    worldRenderer = nullptr;
}
