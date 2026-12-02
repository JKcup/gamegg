#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>

class KeyboardInput {
private:
    std::array<bool, SDL_SCANCODE_COUNT> keysDown{};
    std::array<bool, SDL_SCANCODE_COUNT> keysPressed{};
    std::array<bool, SDL_SCANCODE_COUNT> keysReleased{};

    static bool IsValidScancode(SDL_Scancode scancode);

public:
    void BeginFrame();
    void ProcessEvent(const SDL_Event& event);

    bool IsKeyDown(SDL_Scancode scancode) const;
    bool WasKeyPressed(SDL_Scancode scancode) const;
    bool WasKeyReleased(SDL_Scancode scancode) const;
};