#pragma once

#include "world/world.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Owns the voxel World.
// Provides: World.
class WorldSubcore final : public gamegg::core::ISubcore {
private:
    World world;

public:
    std::string GetId() const override { return "world"; }

    std::vector<std::string> GetDependencies() const override {
        return {"resources"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext&) override {}

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
