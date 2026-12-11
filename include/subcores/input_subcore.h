#pragma once

#include "input/input.h"
#include "subcores/app_services.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Polls SDL events once per tick and feeds Input. Handles window close / Esc.
// Provides: Input.
class InputSubcore final : public gamegg::core::ISubcore {
private:
    Input input;
    AppControl* control = nullptr;

public:
    std::string GetId() const override { return "input"; }

    std::vector<std::string> GetDependencies() const override {
        return {"app", "window"};
    }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext& update) override;

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
