
#pragma once

#include <SDL3/SDL.h>

#include <array>

class MouseInput {
private:
    static constexpr std::size_t BUTTON_COUNT = 8;

    std::array<bool, BUTTON_COUNT> buttonsDown{};
    std::array<bool, BUTTON_COUNT> buttonsPressed{};
    std::array<bool, BUTTON_COUNT> buttonsReleased{};

    float mouseX = 0.0f;
    float mouseY = 0.0f;

    float deltaX = 0.0f;
    float deltaY = 0.0f;

    static bool IsValidButton(Uint8 button);

public:
    void BeginFrame();
    void ProcessEvent(const SDL_Event& event);

    bool IsButtonDown(Uint8 button) const;
    bool WasButtonPressed(Uint8 button) const;
    bool WasButtonReleased(Uint8 button) const;

    float GetX() const;
    float GetY() const;

    float GetDeltaX() const;
    float GetDeltaY() const;
};
