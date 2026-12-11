#include "input/keyboard_input.h"

bool KeyboardInput::IsValidScancode(SDL_Scancode scancode) {
    return scancode > SDL_SCANCODE_UNKNOWN &&
           scancode < SDL_SCANCODE_COUNT;
}

void KeyboardInput::BeginFrame() {
    keysPressed.fill(false);
    keysReleased.fill(false);
}

void KeyboardInput::ProcessEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN) {
        const SDL_Scancode scancode = event.key.scancode;

        if (!IsValidScancode(scancode))
            return;

        const std::size_t index =
            static_cast<std::size_t>(scancode);

        if (!keysDown[index] && !event.key.repeat) {
            keysPressed[index] = true;
        }

        keysDown[index] = true;
    }

    if (event.type == SDL_EVENT_KEY_UP) {
        const SDL_Scancode scancode = event.key.scancode;

        if (!IsValidScancode(scancode))
            return;

        const std::size_t index =
            static_cast<std::size_t>(scancode);

        if (keysDown[index]) {
            keysReleased[index] = true;
        }

        keysDown[index] = false;
    }

    // Не оставляем клавиши зажатыми после потери фокуса окна.
    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        for (std::size_t i = 0; i < keysDown.size(); ++i) {
            if (keysDown[i]) {
                keysReleased[i] = true;
            }
        }

        keysDown.fill(false);
    }
}

bool KeyboardInput::IsKeyDown(SDL_Scancode scancode) const {
    if (!IsValidScancode(scancode))
        return false;

    return keysDown[static_cast<std::size_t>(scancode)];
}

bool KeyboardInput::WasKeyPressed(SDL_Scancode scancode) const {
    if (!IsValidScancode(scancode))
        return false;

    return keysPressed[static_cast<std::size_t>(scancode)];
}

bool KeyboardInput::WasKeyReleased(SDL_Scancode scancode) const {
    if (!IsValidScancode(scancode))
        return false;

    return keysReleased[static_cast<std::size_t>(scancode)];
}