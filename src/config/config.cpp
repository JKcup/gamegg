#include "config/config.h"

#include <nlohmann/json.hpp>

#include <string>
#include <fstream>
#include <stdexcept>
#include <utility>

using json = nlohmann::json;

bool Config::LoadFromFile(
    const std::filesystem::path& path,
    std::string& error
) {
    error.clear();

    try {
        std::ifstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error(
                "Cannot open config file: " + path.u8string()
            );
        }

        json root;
        file >> root;

        if (!root.is_object()) {
            throw std::runtime_error(
                "Config root must be an object"
            );
        }

        // App status

        const std::string status =
            root.at("app_status").get<std::string>();

        AppStatus loadedAppStatus;

        if (status == "dev") {
            loadedAppStatus = AppStatus::Dev;
        }
        else if (status == "release") {
            loadedAppStatus = AppStatus::Release;
        }
        else {
            throw std::runtime_error(
                "Invalid app_status: " + status +
                ". Expected 'dev' or 'release'"
            );
        }

        // Window

        const json& windowJson = root.at("window");

        if (!windowJson.is_object()) {
            throw std::runtime_error(
                "'window' must be an object"
            );
        }

        WindowSettings loadedWindow;

        loadedWindow.title =
            windowJson.at("title").get<std::string>();

        loadedWindow.width =
            windowJson.at("width").get<int>();

        loadedWindow.height =
            windowJson.at("height").get<int>();

        loadedWindow.maxFPS =
            windowJson.at("max_fps").get<int>();

        if (loadedWindow.title.empty()) {
            throw std::runtime_error(
                "Window title cannot be empty"
            );
        }

        if (loadedWindow.width <= 0 ||
            loadedWindow.height <= 0) {
            throw std::runtime_error(
                "Window dimensions must be positive"
            );
        }

        if (loadedWindow.maxFPS < 0) {
            throw std::runtime_error(
                "max_fps cannot be negative"
            );
        }

        // Graphics

        const json& graphicsJson = root.at("graphics");

        if (!graphicsJson.is_object()) {
            throw std::runtime_error(
                "'graphics' must be an object"
            );
        }

        GraphicsSettings loadedGraphics;

        loadedGraphics.vsync =
            graphicsJson.at("vsync").get<bool>();

        // Resources

        const json& resourcesJson = root.at("resources");

        if (!resourcesJson.is_object()) {
            throw std::runtime_error(
                "'resources' must be an object"
            );
        }

        ResourceSettings loadedResources;

        loadedResources.blockRegistry =
            resourcesJson.at("block_registry").get<std::string>();

        loadedResources.blockShaderVertex =
            resourcesJson.at("block_shader_vertex").get<std::string>();

        loadedResources.blockShaderFragment =
            resourcesJson.at("block_shader_fragment").get<std::string>();

        loadedResources.font =
            resourcesJson.at("font").get<std::string>();

        if (loadedResources.blockRegistry.empty() ||
            loadedResources.blockShaderVertex.empty() ||
            loadedResources.blockShaderFragment.empty() ||
            loadedResources.font.empty()) {
            throw std::runtime_error(
                "Resource paths cannot be empty"
            );
        }

        // Debug

        const json& debugJson = root.at("debug");

        if (!debugJson.is_object()) {
            throw std::runtime_error(
                "'debug' must be an object"
            );
        }

        DebugSettings loadedDebug;

        loadedDebug.showInfoWindow =
            debugJson.at("show_info_window").get<bool>();

        // Apply settings after successful parsing.

        appStatus = loadedAppStatus;
        window = std::move(loadedWindow);
        graphics = std::move(loadedGraphics);
        resources = std::move(loadedResources);
        debug = std::move(loadedDebug);

        return true;
    }
    catch (const std::exception& exception) {
        error = exception.what();
        return false;
    }
}

Config::AppStatus Config::GetAppStatus() const {
    return appStatus;
}

const Config::WindowSettings& Config::GetWindow() const {
    return window;
}

const Config::GraphicsSettings& Config::GetGraphics() const {
    return graphics;
}

const Config::ResourceSettings& Config::GetResources() const {
    return resources;
}

const Config::DebugSettings& Config::GetDebug() const {
    return debug;
}