
#pragma once

class RenderState {
public:
    static void Initialize();

    static void EnableDepthTest();
    static void DisableDepthTest();

    static void EnableBlending();
    static void DisableBlending();

    static void SetDepthWrite(bool enabled);
};
