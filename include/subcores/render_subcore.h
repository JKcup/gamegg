#pragma once

#include "physics/raycast.h"
#include "render/block_outline_renderer.h"
#include "render/camera.h"
#include "render/world_renderer.h"
#include "core/window.h"
#include "ui/info_window.h"
#include "subcores/resource_subcore.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Draws the frame: world, block outline, debug UI, swap buffers.
// Depends on everything it draws, so it always updates last.
class RenderSubcore final : public gamegg::core::ISubcore {
private:
    BlockOutlineRenderer blockOutlineRenderer;

    Window* window = nullptr;
    BlockResources* blocks = nullptr;
    const Camera* camera = nullptr;
    const RaycastResult* raycastResult = nullptr;
    WorldRenderer* worldRenderer = nullptr;
    InfoWindow* infoWindow = nullptr;

    bool outlineInitialized = false;

public:
    std::string GetId() const override { return "render"; }

    std::vector<std::string> GetDependencies() const override {
        return {
            "window", "resources", "camera",
            "interaction", "world_renderer", "debug_ui"
        };
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
