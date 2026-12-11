#pragma once

#include "input/input.h"
#include "physics/raycast.h"
#include "render/world_renderer.h"
#include "subcores/app_services.h"
#include "ui/info_window.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// F3 debug overlay: owns InfoWindow and refreshes its text.
// Provides: InfoWindow (drawn by RenderSubcore).
class DebugUiSubcore final : public gamegg::core::ISubcore {
private:
    InfoWindow infoWindow;

    const Input* input = nullptr;
    const AppControl* control = nullptr;
    const RaycastResult* raycastResult = nullptr;
    const WorldRenderer* worldRenderer = nullptr;

    bool infoWindowInitialized = false;
    float debugUpdateTimer = 0.0f;

    void UpdateDebugInfo(float deltaTime);

public:
    std::string GetId() const override { return "debug_ui"; }

    std::vector<std::string> GetDependencies() const override {
        return {
            "config", "window", "input", "app",
            "interaction", "world_renderer"
        };
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
