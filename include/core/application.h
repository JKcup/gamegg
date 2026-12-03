
#pragma once

#include "core/window.h"
#include "render/block_outline_renderer.h"
#include "physics/raycast.h"
#include "core/timer.h"
#include "input/input.h"
#include "render/shader.h"
#include "render/camera.h"
#include "render/world_renderer.h"
#include "world/world.h"
#include "world/block_registry.h"
#include "ui/info_window.h"
#include "resource/resource_manager.h"
#include "resource/texture_resource.h"

#include <SDL3/SDL.h>
#include <glad/gl.h>
#include <string>


class Application {
private:
    Window window;
    Timer timer;
    Input input;

    Shader shader;
    ResourceHandle<TextureResource> blockTexture;

    Camera camera;
    World world;
    BlockRegistry blockRegistry;
    WorldRenderer worldRenderer;
    InfoWindow infoWindow;

    GLint viewLocation = -1;
    GLint projectionLocation = -1;
    GLint textureLocation = -1;

    RaycastResult raycastResult;
    BlockOutlineRenderer blockOutlineRenderer;

    bool running = false;
    bool testBlockRemoved = false;

    bool shaderInitialized = false;
    bool textureInitialized = false;
    bool infoWindowInitialized = false;

    float mouseSensitivity = 0.002f;
    float moveSpeed = 4.0f;
    float fastSpeed = 10.0f;


    float raycastDistance = 6.0f;

    float debugUpdateTimer = 0.0f;

    int maxFPS = 60;

private:

    ResourceManager resourceManager;

    bool ParseArguments(int argc, char* argv[]);

    bool InitializeResources();

    void ProcessEvents();
    void Update();
    void UpdateCamera(float deltaTime);
    void UpdateDebugInfo(float deltaTime);
    void UpdateRaycast();
    void Render();

    void UpdateWorldInteraction();

public:
    bool Initialize(int argc, char* argv[]);

    void Run();
    void Shutdown();
};
