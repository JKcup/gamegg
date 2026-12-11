#pragma once

#include "core/timer.h"

#include <filesystem>
#include <string>

// Services published by ConfigSubcore and AppSubcore.

struct AppPaths {
    std::filesystem::path executableDirectory;
    std::filesystem::path assetDirectory;

    std::filesystem::path ResolveAssetPath(
        const std::string& relativePath
    ) const {
        const std::filesystem::path path =
            std::filesystem::u8path(relativePath);

        if (path.is_absolute()) {
            return path.lexically_normal();
        }

        return (assetDirectory / path).lexically_normal();
    }
};

// Command line values that override the config.
struct LaunchOptions {
    int maxFPS = 0;
};

// Frame timer and the "keep running" flag of the main loop.
struct AppControl {
    bool running = true;
    Timer timer;

    void RequestQuit() { running = false; }
};
