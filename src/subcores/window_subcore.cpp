#include "subcores/window_subcore.h"

#include "config/config.h"
#include "subcores/subcore_utils.h"

bool WindowSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    auto* config = subcore_utils::Require<Config>(
        context, error, GetId(), "Config"
    );

    if (!config) {
        return false;
    }

    const auto& settings = config->GetWindow();

    initializeAttempted = true;

    if (!window.Initialize(
        settings.title.c_str(),
        settings.width,
        settings.height,
        config->GetGraphics().vsync
    )) {
        return subcore_utils::Fail(
            error,
            gamegg::core::ErrorCode::InitializationFailed,
            GetId(),
            "Failed to initialize the window."
        );
    }

    context.Services().Provide(window);

    return true;
}

void WindowSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<Window>();

    if (initializeAttempted) {
        window.Shutdown();
        initializeAttempted = false;
    }
}
