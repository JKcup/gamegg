#include "domcore/dom_core.h"

#include "subcores/app_services.h"
#include "subcores/app_subcore.h"
#include "subcores/camera_subcore.h"
#include "subcores/config_subcore.h"
#include "subcores/debug_ui_subcore.h"
#include "subcores/input_subcore.h"
#include "subcores/interaction_subcore.h"
#include "subcores/render_subcore.h"
#include "subcores/resource_subcore.h"
#include "subcores/window_subcore.h"
#include "subcores/world_renderer_subcore.h"
#include "subcores/world_subcore.h"

#include <iostream>
#include <memory>

int main(int argc, char* argv[]) {
    gamegg::core::DomCore core;
    gamegg::core::ErrorMessage error;

    // DomCore initializes Subcores by dependencies and updates them in the
    // same order every tick. Registration order only breaks ties.
    const bool registered =
        core.AddSubcore(std::make_unique<ConfigSubcore>(argc, argv), &error) &&
        core.AddSubcore(std::make_unique<AppSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<WindowSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<InputSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<ResourceSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<WorldSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<CameraSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<InteractionSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<WorldRendererSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<DebugUiSubcore>(), &error) &&
        core.AddSubcore(std::make_unique<RenderSubcore>(), &error);

    if (!registered || !core.Initialize(&error)) {
        std::cerr << "[" << error.source << "] "
                  << error.message << '\n';
        return 1;
    }

    AppControl* app = core.Services().Get<AppControl>();

    while (app->running) {
        app->timer.BeginFrame();

        if (!core.Update(app->timer.GetDeltaTime(), &error)) {
            std::cerr << "[" << error.source << "] "
                      << error.message << '\n';
            break;
        }

        app->timer.EndFrame();
    }

    core.Shutdown();

    return 0;
}
