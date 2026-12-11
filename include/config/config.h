#pragma once

#include <filesystem>
#include <string>

class Config {
public:
    enum class AppStatus {
        Dev,
        Release
    };

    struct WindowSettings {
        std::string title;
        int width = 0;
        int height = 0;
        int maxFPS = 0;
    };

    struct GraphicsSettings {
        bool vsync = true;
    };

    struct ResourceSettings {
        std::string blockRegistry;
        std::string blockShaderVertex;
        std::string blockShaderFragment;
        std::string font;
    };

    struct DebugSettings {
        bool showInfoWindow = true;
    };

private:
    AppStatus appStatus = AppStatus::Dev;

    WindowSettings window;
    GraphicsSettings graphics;
    ResourceSettings resources;
    DebugSettings debug;

public:
    bool LoadFromFile(
        const std::filesystem::path& path,
        std::string& error
    );

    AppStatus GetAppStatus() const;

    const WindowSettings& GetWindow() const;
    const GraphicsSettings& GetGraphics() const;
    const ResourceSettings& GetResources() const;
    const DebugSettings& GetDebug() const;
};