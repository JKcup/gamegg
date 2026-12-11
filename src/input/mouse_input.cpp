
#include "input/mouse_input.h"

bool MouseInput::IsValidButton(Uint8 button) {
    return button > 0 && button < BUTTON_COUNT;
}

void MouseInput::BeginFrame() {
    buttonsPressed.fill(false);
    buttonsReleased.fill(false);

    deltaX = 0.0f;
    deltaY = 0.0f;
}

void MouseInput::ProcessEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        mouseX = event.motion.x;
        mouseY = event.motion.y;

        deltaX += event.motion.xrel;
        deltaY += event.motion.yrel;
    }

    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        const Uint8 button = event.button.button;

        if (!IsValidButton(button))
            return;

        if (!buttonsDown[button]) {
            buttonsPressed[button] = true;
        }

        buttonsDown[button] = true;
    }

    if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const Uint8 button = event.button.button;

        if (!IsValidButton(button))
            return;

        if (buttonsDown[button]) {
            buttonsReleased[button] = true;
        }

        buttonsDown[button] = false;
    }

    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        for (std::size_t i = 0; i < BUTTON_COUNT; ++i) {
            if (buttonsDown[i]) {
                buttonsReleased[i] = true;
            }
        }

        buttonsDown.fill(false);
    }
}

bool MouseInput::IsButtonDown(Uint8 button) const {
    return IsValidButton(button) && buttonsDown[button];
}

bool MouseInput::WasButtonPressed(Uint8 button) const {
    return IsValidButton(button) && buttonsPressed[button];
}

bool MouseInput::WasButtonReleased(Uint8 button) const {
    return IsValidButton(button) && buttonsReleased[button];
}

float MouseInput::GetX() const {
    return mouseX;
}

float MouseInput::GetY() const {
    return mouseY;
}

float MouseInput::GetDeltaX() const {
    return deltaX;
}

float MouseInput::GetDeltaY() const {
    return deltaY;
}
