#pragma once

#include "input/input.h"
#include "render/camera.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Owns the Camera: mouse look and WASD/Space/Ctrl/Shift movement.
// Provides: Camera.
class CameraSubcore final : public gamegg::core::ISubcore {
private:
    Camera camera;
    const Input* input = nullptr;

    float mouseSensitivity = 0.002f;
    float moveSpeed = 4.0f;
    float fastSpeed = 10.0f;

public:
    std::string GetId() const override { return "camera"; }

    std::vector<std::string> GetDependencies() const override {
        return {"window", "input"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
