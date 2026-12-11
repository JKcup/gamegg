#include "subcores/app_subcore.h"

#include "subcores/subcore_utils.h"

bool AppSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    auto* options = subcore_utils::Require<LaunchOptions>(
        context, error, GetId(), "LaunchOptions"
    );

    if (!options) {
        return false;
    }

    control.running = true;
    control.timer.Initialize(options->maxFPS);

    context.Services().Provide(control);

    return true;
}

void AppSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    control.running = false;
    context.Services().Remove<AppControl>();
}
