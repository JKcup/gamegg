
#pragma once

#include <SDL3/SDL.h>

class Timer {
private:
    Uint64 previousTime = 0;
    Uint64 frequency = 0;

    float deltaTime = 0.0f;
    int maxFPS = 60;

public:
    void Initialize(int maxFPS = 60);

    void BeginFrame();
    void EndFrame();

    float GetDeltaTime() const;
    float GetFPS() const;
    float GetFrameTimeMs() const;

    void SetMaxFPS(int fps);
    int GetMaxFPS() const;
};
