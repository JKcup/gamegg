#pragma once

#include "subcores/app_services.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Owns the frame Timer and the main-loop "running" flag.
// Provides: AppControl.
class AppSubcore final : public gamegg::core::ISubcore {
private:
    AppControl control;

public:
    std::string GetId() const override { return "app"; }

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
