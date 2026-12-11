
#include "input/input.h"

void Input::BeginFrame() {
    keyboard.BeginFrame();
    mouse.BeginFrame();
}

void Input::ProcessEvent(const SDL_Event& event) {
    keyboard.ProcessEvent(event);
    mouse.ProcessEvent(event);
}

const KeyboardInput& Input::GetKeyboard() const {
    return keyboard;
}

const MouseInput& Input::GetMouse() const {
    return mouse;
}
