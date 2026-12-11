#include "core/window.h"

#include <glad/gl.h>

#include <iostream>

bool Window::Initialize(
    const char* title,
    int windowWidth,
    int windowHeight,
    bool vsync
) {
    if (window || context) {
        return false;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL initialization failed: "
                  << SDL_GetError() << '\n';
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_PROFILE_MASK,
        SDL_GL_CONTEXT_PROFILE_CORE
    );

    window = SDL_CreateWindow(
        title,
        windowWidth,
        windowHeight,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "Window creation failed: "
                  << SDL_GetError() << '\n';

        SDL_Quit();
        return false;
    }

    context = SDL_GL_CreateContext(window);

    if (!context) {
        std::cerr << "OpenGL context creation failed: "
                  << SDL_GetError() << '\n';

        SDL_DestroyWindow(window);
        window = nullptr;

        SDL_Quit();
        return false;
    }

    if (!gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress)) {
        std::cerr << "GLAD initialization failed\n";

        SDL_GL_DestroyContext(context);
        context = nullptr;

        SDL_DestroyWindow(window);
        window = nullptr;

        SDL_Quit();
        return false;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (!SDL_GL_SetSwapInterval(vsync ? 1 : 0)) {
        std::cerr << "Warning: failed to set VSync: "
                  << SDL_GetError() << '\n';
    }

    return true;
}

void Window::Shutdown() {
    if (context) {
        SDL_GL_DestroyContext(context);
        context = nullptr;
    }

    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

void Window::SwapBuffers() {
    if (window) {
        SDL_GL_SwapWindow(window);
    }
}

void Window::GetSize(int& outWidth, int& outHeight) const {
    if (!window) {
        outWidth = 0;
        outHeight = 0;
        return;
    }

    SDL_GetWindowSize(window, &outWidth, &outHeight);
}

void Window::GetSizeInPixels(
    int& outWidth,
    int& outHeight
) const {
    if (!window) {
        outWidth = 0;
        outHeight = 0;
        return;
    }

    SDL_GetWindowSizeInPixels(
        window,
        &outWidth,
        &outHeight
    );
}

SDL_Window* Window::GetSDLWindow() const {
    return window;
}

bool Window::IsInitialized() const {
    return window != nullptr && context != nullptr;
}