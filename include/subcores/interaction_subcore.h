#pragma once

#include "input/input.h"
#include "physics/raycast.h"
#include "render/camera.h"
#include "world/world.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Player-to-world interaction: raycast from the camera, break/place blocks,
// and the B test key.
// Provides: RaycastResult (the latest result, refreshed every tick).
class InteractionSubcore final : public gamegg::core::ISubcore {
private:
    const Input* input = nullptr;
    const Camera* camera = nullptr;
    World* world = nullptr;

    RaycastResult raycastResult;

    bool testBlockRemoved = false;
    float raycastDistance = 6.0f;

    void UpdateRaycast();
    void UpdateWorldInteraction();

public:
    std::string GetId() const override { return "interaction"; }

    std::vector<std::string> GetDependencies() const override {
        return {"input", "camera", "world"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
