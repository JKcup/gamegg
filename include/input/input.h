
#pragma once

#include "input/keyboard_input.h"
#include "input/mouse_input.h"

class Input {
private:
    KeyboardInput keyboard;
    MouseInput mouse;

public:
    void BeginFrame();
    void ProcessEvent(const SDL_Event& event);

    const KeyboardInput& GetKeyboard() const;
    const MouseInput& GetMouse() const;
};
