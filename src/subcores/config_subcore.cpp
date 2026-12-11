#include "subcores/config_subcore.h"

#include "subcores/subcore_utils.h"

#include <SDL3/SDL.h>

#include <iostream>
#include <stdexcept>

using gamegg::core::ErrorCode;
using subcore_utils::Fail;

bool ConfigSubcore::ParseArguments(int& maxFPS) {
    // maxFPS уже установлен из Config.
    // Аргументы командной строки могут его переопределить.

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        std::string value;

        if (arg == "--max_fps") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for --max_fps\n";
                return false;
            }

            value = argv[++i];
        }
        else if (arg.rfind("--max_fps=", 0) == 0) {
            value = arg.substr(10);
        }
        else {
            continue;
        }

        try {
            std::size_t parsedLength = 0;

            const int parsedValue = std::stoi(
                value,
                &parsedLength
            );

            if (parsedLength != value.size()) {
                throw std::invalid_argument("invalid FPS value");
            }

            maxFPS = parsedValue;
        }
        catch (const std::exception&) {
            std::cerr << "Invalid --max_fps value: "
                      << value << '\n';
            return false;
        }
    }

    if (maxFPS < 0) {
        std::cerr << "--max_fps cannot be negative\n";
        return false;
    }

    std::cout << "FPS limit: "
              << (maxFPS == 0
                    ? "unlimited"
                    : std::to_string(maxFPS))
              << '\n';

    return true;
}

bool ConfigSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    // Executable directory

    const char* basePath = SDL_GetBasePath();

    if (!basePath) {
        return Fail(
            error, ErrorCode::InitializationFailed, GetId(),
            std::string("Failed to get executable path: ") +
                SDL_GetError()
        );
    }

    paths.executableDirectory = std::filesystem::u8path(basePath);

    if (paths.executableDirectory.filename().empty()) {
        paths.executableDirectory =
            paths.executableDirectory.parent_path();
    }

    // Config + asset directory

    std::filesystem::path configPath;

    switch (config.GetAppStatus()) {
        case Config::AppStatus::Dev:
            configPath =
                paths.executableDirectory.parent_path() /
                "data/config/config.json";
            paths.assetDirectory =
                paths.executableDirectory.parent_path();
            break;

        case Config::AppStatus::Release:
            configPath =
                paths.executableDirectory /
                "data/config/config.json";
            paths.assetDirectory = paths.executableDirectory;
            break;
    }

    std::string configError;

    if (!config.LoadFromFile(configPath, configError)) {
        return Fail(
            error, ErrorCode::InitializationFailed, GetId(),
            "Config error: " + configError
        );
    }

    std::cout << "Config path: "
              << configPath.u8string() << '\n';

    std::cout << "App status: "
              << (config.GetAppStatus() == Config::AppStatus::Dev
                    ? "dev"
                    : "release")
              << '\n';

    std::cout << "Asset directory: "
              << paths.assetDirectory.u8string() << '\n';

    // Значения по умолчанию берём из конфигурации.

    options.maxFPS = config.GetWindow().maxFPS;

    if (!ParseArguments(options.maxFPS)) {
        return Fail(
            error, ErrorCode::InvalidArgument, GetId(),
            "Invalid command line arguments."
        );
    }

    context.Services().Provide(config);
    context.Services().Provide(paths);
    context.Services().Provide(options);

    return true;
}

void ConfigSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<LaunchOptions>();
    context.Services().Remove<AppPaths>();
    context.Services().Remove<Config>();
}
