
#include "core/timer.h"

void Timer::Initialize(int fps) {
    frequency = SDL_GetPerformanceFrequency();
    previousTime = SDL_GetPerformanceCounter();

    deltaTime = 0.0f;
    SetMaxFPS(fps);
}

void Timer::BeginFrame() {
    const Uint64 currentTime = SDL_GetPerformanceCounter();

    deltaTime = static_cast<float>(
        static_cast<double>(currentTime - previousTime) /
        static_cast<double>(frequency)
    );

    previousTime = currentTime;
}

void Timer::EndFrame() {
    if (maxFPS <= 0)
        return;

    const double targetFrameTime = 1.0 / maxFPS;

    const Uint64 currentTime = SDL_GetPerformanceCounter();

    const double elapsedTime =
        static_cast<double>(currentTime - previousTime) /
        static_cast<double>(frequency);

    const double remainingTime = targetFrameTime - elapsedTime;

    if (remainingTime > 0.0) {
        SDL_DelayNS(
            static_cast<Uint64>(remainingTime * 1'000'000'000.0)
        );
    }
}

float Timer::GetDeltaTime() const {
    return deltaTime;
}

float Timer::GetFPS() const {
    return deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;
}

float Timer::GetFrameTimeMs() const {
    return deltaTime * 1000.0f;
}

void Timer::SetMaxFPS(int fps) {
    maxFPS = fps < 0 ? 0 : fps;
}

int Timer::GetMaxFPS() const {
    return maxFPS;
}
