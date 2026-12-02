
#pragma once

#include <SDL3/SDL.h>

class Window {
private:
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;

    int width = 1280;
    int height = 720;

public:
    bool Initialize(
        const char* title,
        int width,
        int height
    );

    void Shutdown();

    void SwapBuffers();

    void GetSize(int& width, int& height) const;
    void GetSizeInPixels(int& width, int& height) const;

    SDL_Window* GetSDLWindow() const;

    bool IsInitialized() const;
};
