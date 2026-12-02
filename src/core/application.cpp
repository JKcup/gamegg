
#include "core/application.h"
#include "render/render_state.h"

#include "math/vec3.h"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <stdexcept>



bool Application::ParseArguments(int argc, char* argv[]) {
    maxFPS = 60;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        std::string value;

        if (arg == "--max_fps") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for --max_fps\n";
                return false;
            }

            value = argv[++i];
        }
        else if (arg.rfind("--max_fps=", 0) == 0) {
            value = arg.substr(10);
        }
        else {
            continue;
        }

        try {
            std::size_t parsedLength = 0;
            const int parsedValue = std::stoi(value, &parsedLength);

            if (parsedLength != value.size()) {
                throw std::invalid_argument("invalid FPS value");
            }

            maxFPS = parsedValue;
        }
        catch (const std::exception&) {
            std::cerr << "Invalid --max_fps value: "
                      << value << '\n';
            return false;
        }
    }

    if (maxFPS < 0) {
        std::cerr << "--max_fps cannot be negative\n";
        return false;
    }

    std::cout << "FPS limit: "
              << (maxFPS == 0
                    ? "unlimited"
                    : std::to_string(maxFPS))
              << '\n';

    return true;
}

bool Application::Initialize(int argc, char* argv[]) {
    if (!ParseArguments(argc, argv)) {
        return false;
    }

    if (!window.Initialize("GamEgg", 1280, 720)) {
        return false;
    }

    timer.Initialize(maxFPS);

    if (!InitializeResources()) {
        Shutdown();
        return false;
    }

    if (!blockOutlineRenderer.Initialize()) {
        std::cerr << "Failed to initialize BlockOutlineRenderer\n";
        return false;
    }

    running = true;

    return true;
}

bool Application::InitializeResources() {
    // Shader

    if (!shader.CreateFromFiles(
        "data/shaders/block.vert",
        "data/shaders/block.frag"
    )) {
        std::cerr << "Failed to create shader\n";
        return false;
    }

    shaderInitialized = true;

    // Block Registry

    std::string registryError;

    if (!blockRegistry.LoadFromFile(
        "data/blocks.json",
        registryError
    )) {
        std::cerr << "Block Registry error: "
                  << registryError << '\n';
        return false;
    }

    std::cout << "Registered blocks: "
              << blockRegistry.Size() << '\n';

    const BlockDefinition* stone =
        blockRegistry.Get(BlockType::Stone);

    if (stone) {
        std::cout << "Stone ID: "
                  << static_cast<int>(stone->id) << '\n';

        std::cout << "Stone name: "
                  << stone->name << '\n';

        std::cout << "Stone texture: "
                  << stone->textures.nx.file << '\n';
    }

    // Texture

    if (!blockTexture.LoadAtlas(blockRegistry.GetTextureFiles())) {
        std::cerr << "Failed to load block texture\n";
        return false;
    }

    textureInitialized = true;

    // World

    world.CreateTestWorld();

    // World Renderer

    worldRenderer.Build(world, blockRegistry);

    // Info Window

    if (!infoWindow.Initialize(
        "data/fonts/DejaVuSans.ttf",
        16
    )) {
        std::cerr << "Failed to initialize InfoWindow\n";
        return false;
    }

    infoWindowInitialized = true;

    infoWindow.SetLines({
        "GamEgg Debug Information",
        "InfoWindow is working!",
        "Press F3 to toggle"
    });

    // Camera

    camera.SetPosition({24.0f, 20.0f, 70.0f});
    camera.Rotate(-0.25f, 0.0f);

    SDL_SetWindowRelativeMouseMode(
        window.GetSDLWindow(),
        true
    );

    // Uniform locations

    shader.Use();

    viewLocation = glGetUniformLocation(
        shader.ID,
        "view"
    );

    projectionLocation = glGetUniformLocation(
        shader.ID,
        "projection"
    );

    textureLocation = glGetUniformLocation(
        shader.ID,
        "blockTexture"
    );

    glUniform1i(textureLocation, 0);

    return true;
}

void Application::ProcessEvents() {
    SDL_Event event;

    input.BeginFrame();

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        }

        input.ProcessEvent(event);

        // Mouse look
    }

    const MouseInput& mouse = input.GetMouse();

    camera.Rotate(
        -mouse.GetDeltaY() * mouseSensitivity,
        mouse.GetDeltaX() * mouseSensitivity
    );

    const KeyboardInput& keyboard = input.GetKeyboard();

    // Toggle debug window

    if (keyboard.WasKeyPressed(SDL_SCANCODE_F3)) {
        infoWindow.Toggle();

        std::cout << "InfoWindow: "
                  << (infoWindow.IsVisible() ? "ON" : "OFF")
                  << '\n';
    }

    // Test block

    if (keyboard.WasKeyPressed(SDL_SCANCODE_B)) {
        testBlockRemoved = !testBlockRemoved;

        world.SetBlock(
            8,
            15,
            8,
            testBlockRemoved
                ? BlockType::Air
                : BlockType::Grass
        );
    }

    // Exit

    if (keyboard.WasKeyPressed(SDL_SCANCODE_ESCAPE)) {
        running = false;
    }
}

void Application::UpdateCamera(float deltaTime) {
    const KeyboardInput& keyboard = input.GetKeyboard();    
    

    Vec3 forward = camera.GetForward();

    forward.y = 0.0f;
    forward = forward.Normalize();

    const Vec3 worldUp{0.0f, 1.0f, 0.0f};

    const Vec3 right = Vec3::Cross(
        camera.GetForward(),
        worldUp
    ).Normalize();

    Vec3 movement{};

    if (keyboard.IsKeyDown(SDL_SCANCODE_W))
        movement = movement + forward;

    if (keyboard.IsKeyDown(SDL_SCANCODE_S))
        movement = movement - forward;

    if (keyboard.IsKeyDown(SDL_SCANCODE_D))
        movement = movement + right;

    if (keyboard.IsKeyDown(SDL_SCANCODE_A))
        movement = movement - right;

    if (keyboard.IsKeyDown(SDL_SCANCODE_SPACE))
        movement.y += 1.0f;

    if (keyboard.IsKeyDown(SDL_SCANCODE_LCTRL))
        movement.y -= 1.0f;

    if (movement.Length() > 0.0f) {
        movement = movement.Normalize();

        const float speed =
            keyboard.IsKeyDown(SDL_SCANCODE_LSHIFT)
                ? fastSpeed
                : moveSpeed;

        camera.Move(movement * speed * deltaTime);
    }

}

void Application::UpdateDebugInfo(float deltaTime) {
    if (!infoWindow.IsVisible()) {
        return;
    }

    debugUpdateTimer += deltaTime;

    if (debugUpdateTimer < 0.25f) {
        return;
    }

    debugUpdateTimer = 0.0f;

    const WorldRendererStats& stats =
        worldRenderer.GetStats();

    std::ostringstream fpsText;
    fpsText << std::fixed << std::setprecision(1)
            << "FPS: " << timer.GetFPS();

    std::ostringstream frameText;
    frameText << std::fixed << std::setprecision(2)
              << "Frame time: "
              << timer.GetFrameTimeMs() << " ms";

    std::ostringstream meshTimeText;
    meshTimeText << std::fixed << std::setprecision(3)
                 << "Mesh build time: "
                 << stats.meshBuildTimeMs << " ms";

                 std::ostringstream raycastText;
std::ostringstream blockPositionText;
std::ostringstream previousPositionText;
std::ostringstream normalText;

if (raycastResult.hit) {
    raycastText << std::fixed << std::setprecision(2)
                << "Raycast: HIT (" << raycastResult.distance << " blocks)";

    blockPositionText
        << "Block: "
        << static_cast<int>(raycastResult.blockPosition.x) << ", "
        << static_cast<int>(raycastResult.blockPosition.y) << ", "
        << static_cast<int>(raycastResult.blockPosition.z);

    previousPositionText
        << "Previous: "
        << static_cast<int>(raycastResult.previousPosition.x) << ", "
        << static_cast<int>(raycastResult.previousPosition.y) << ", "
        << static_cast<int>(raycastResult.previousPosition.z);

    normalText
        << "Normal: "
        << raycastResult.normal.x << ", "
        << raycastResult.normal.y << ", "
        << raycastResult.normal.z;
}
else {
    raycastText << "Raycast: MISS";
    blockPositionText << "Block: none";
    previousPositionText << "Previous: none";
    normalText << "Normal: none";
}

    infoWindow.SetLines({
        "GamEgg Debug Information",
        "------------------------",
        fpsText.str(),
        frameText.str(),
        "",
        "World chunks: " +
            std::to_string(stats.worldChunkCount),
        "GPU meshes: " +
            std::to_string(stats.gpuMeshCount),
        "Vertices: " +
            std::to_string(stats.vertexCount),
        "Indices: " +
            std::to_string(stats.indexCount),
        "",
        "Rebuilt this frame: " +
            std::to_string(stats.rebuiltMeshesThisFrame),
        "Total mesh rebuilds: " +
            std::to_string(stats.totalMeshRebuilds),
        meshTimeText.str(),
        "",
        "Raycast",
        raycastText.str(),
        blockPositionText.str(),
        previousPositionText.str(),
        normalText.str(),
        "F3 - Toggle debug window"
    });
}

void Application::Update() {
    const float deltaTime = timer.GetDeltaTime();

    UpdateCamera(deltaTime);

    UpdateRaycast();

    UpdateWorldInteraction();

    worldRenderer.Update(world);

    UpdateDebugInfo(deltaTime);
}

void Application::Render() {
    int width = 0;
    int height = 0;

    window.GetSizeInPixels(width, height);

    if (width <= 0 || height <= 0) {
        return;
    }

    glViewport(0, 0, width, height);

    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    // Camera matrices

    const Mat4 view = camera.GetViewMatrix();

    const float aspectRatio =
        static_cast<float>(width) /
        static_cast<float>(height);

    const Mat4 projection =
        camera.GetProjectionMatrix(aspectRatio);

    // GPU uniforms

    shader.Use();

    glUniformMatrix4fv(
        viewLocation,
        1,
        GL_TRUE,
        view.data.data()
    );

    glUniformMatrix4fv(
        projectionLocation,
        1,
        GL_TRUE,
        projection.data.data()
    );

    // Render world

    blockTexture.Bind(0);

    worldRenderer.Render();

    // Render selected block outline

    blockOutlineRenderer.Render(
        shader.ID,
        view,
        projection,
        raycastResult
    );

    // Render UI

    if (infoWindow.IsVisible()) {
        glViewport(0, 0, width, height);

        RenderState::DisableDepthTest();
        RenderState::SetDepthWrite(false);
        RenderState::EnableBlending();

        infoWindow.Render(width, height);

        RenderState::SetDepthWrite(true);
        RenderState::EnableDepthTest();
    }

    window.SwapBuffers();
}

void Application::Run() {
    while (running) {
        timer.BeginFrame();

        ProcessEvents();

        if (!running) {
            break;
        }

        Update();
        Render();

        timer.EndFrame();
    }
}

void Application::Shutdown() {
    running = false;

    // GPU-ресурсы уничтожаем до OpenGL-контекста.

    worldRenderer.Destroy();

    if (infoWindowInitialized) {
        infoWindow.Destroy();
        infoWindowInitialized = false;
    }

    if (textureInitialized) {
        blockTexture.Destroy();
        textureInitialized = false;
    }

    blockOutlineRenderer.Destroy();

    if (shaderInitialized) {
        shader.Destroy();
        shaderInitialized = false;
    }

    if (window.IsInitialized()) {
        window.Shutdown();
    }
}

void Application::UpdateRaycast() {
    const Ray ray(
        camera.GetPosition(),
        camera.GetForward()
    );

    raycastResult = Raycast::Cast(
        world,
        ray,
        raycastDistance
    );
}

void Application::UpdateWorldInteraction() {
    const MouseInput& mouse = input.GetMouse();

    // Удаление блока
    if (mouse.WasButtonPressed(SDL_BUTTON_LEFT)) {
        if (raycastResult.hit) {
            const Vec3& position = raycastResult.blockPosition;

            world.SetBlock(
                static_cast<int>(position.x),
                static_cast<int>(position.y),
                static_cast<int>(position.z),
                BlockType::Air
            );
        }
    }

    // Установка блока
    if (mouse.WasButtonPressed(SDL_BUTTON_RIGHT)) {
        if (!raycastResult.hit) {
            return;
        }

        const Vec3& previous = raycastResult.previousPosition;
        const Vec3& target = raycastResult.blockPosition;

        if (
            previous.x == target.x &&
            previous.y == target.y &&
            previous.z == target.z
        ) {
            return;
        }

        world.SetBlock(
            static_cast<int>(previous.x),
            static_cast<int>(previous.y),
            static_cast<int>(previous.z),
            BlockType::Stone
        );
    }
}