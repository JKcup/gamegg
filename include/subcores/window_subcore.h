#pragma once

#include "core/window.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Owns the SDL window and the OpenGL context.
// Provides: Window.
class WindowSubcore final : public gamegg::core::ISubcore {
private:
    Window window;
    bool initializeAttempted = false;

public:
    std::string GetId() const override { return "window"; }

    std::vector<std::string> GetDependencies() const override {
        return {"config"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext&) override {}

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
