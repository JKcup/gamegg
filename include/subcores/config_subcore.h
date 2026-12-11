#pragma once

#include "config/config.h"
#include "subcores/app_services.h"
#include "domcore/subcore.h"

#include <string>
#include <vector>

// Resolves executable/asset directories, loads config.json and parses CLI.
// Provides: Config, AppPaths, LaunchOptions.
class ConfigSubcore final : public gamegg::core::ISubcore {
private:
    int argc;
    char** argv;

    Config config;
    AppPaths paths;
    LaunchOptions options;

    bool ParseArguments(int& maxFPS);

public:
    ConfigSubcore(int argc, char** argv) : argc(argc), argv(argv) {}

    std::string GetId() const override { return "config"; }

    bool Run(
        gamegg::core::SubcoreContext& context,
        gamegg::core::ErrorMessage& error
    ) override;

    void Update(const gamegg::core::UpdateContext&) override {}

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override;
};
