#pragma once

#include "render/world_renderer.h"
#include "world/world.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Builds and refreshes chunk meshes. Drawing itself is done by RenderSubcore.
// Provides: WorldRenderer.
class WorldRendererSubcore final : public gamegg::core::ISubcore {
private:
    WorldRenderer worldRenderer;
    World* world = nullptr;

    bool built = false;

public:
    std::string GetId() const override { return "world_renderer"; }

    std::vector<std::string> GetDependencies() const override {
        return {"world", "resources"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
