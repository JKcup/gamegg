#include "subcores/input_subcore.h"

#include "subcores/subcore_utils.h"

#include <SDL3/SDL.h>

bool InputSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    control = subcore_utils::Require<AppControl>(
        context, error, GetId(), "AppControl"
    );

    if (!control) {
        return false;
    }

    context.Services().Provide(input);

    return true;
}

void InputSubcore::Update(const gamegg::core::UpdateContext&) {
    SDL_Event event;

    input.BeginFrame();

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            control->RequestQuit();
        }

        input.ProcessEvent(event);
    }

    // Exit

    if (input.GetKeyboard().WasKeyPressed(SDL_SCANCODE_ESCAPE)) {
        control->RequestQuit();
    }
}

void InputSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<Input>();
    control = nullptr;
}
