#include <cstdarg>

#include <SDL3/SDL.h>
#include <glad/gl.h>

#include <iostream>
#include <string>

#include "render/texture.h"
#include "render/shader.h"
#include "render/camera.h"
#include "render/world_renderer.h"

#include "world/world.h"
#include "world/block_registry.h"

#include "math/vec3.h"

const std::string vertexShader = R"(
#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aUV;

out vec2 texCoord;

uniform mat4 view;
uniform mat4 projection;

void main() {
    texCoord = aUV;

    gl_Position = projection * view * vec4(aPos, 1.0);
}
)";

const std::string fragmentShader = R"(
#version 330 core

in vec2 texCoord;

out vec4 FragColor;

uniform sampler2D blockTexture;

void main() {
    vec4 color = texture(blockTexture, texCoord);

    if (color.a < 0.1)
        discard;

    FragColor = color;
}
)";

int main() {
    // SDL

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_PROFILE_MASK,
        SDL_GL_CONTEXT_PROFILE_CORE
    );

    SDL_Window* window = SDL_CreateWindow(
        "Voxel Engine",
        1280,
        720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);

    if (!context) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // GLAD

    if (!gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress)) {
        std::cerr << "GLAD initialization failed\n";

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);

    // Shader

    Shader shader;

    if (!shader.Create(vertexShader, fragmentShader)) {
        std::cerr << "Failed to create shader\n";

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    // Block Registry

    BlockRegistry blockRegistry;

    std::string registryError;

    if (!blockRegistry.LoadFromFile(
        "data/blocks.json",
        registryError
    )) {
        std::cerr << "Block Registry error: "
                  << registryError << '\n';

        shader.Destroy();

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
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

    Texture2D blockTexture;

    if (!blockTexture.LoadAtlas(
        "ui/texture/block/test_texture.jpg",
        "ui/texture/block/stone_block.png"
    )) {
        std::cerr << "Failed to load block texture\n";

        shader.Destroy();

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    // World

    World world;
    world.CreateTestWorld();

    // World Renderer

    WorldRenderer worldRenderer;
    worldRenderer.Build(world, blockRegistry);

    // Camera

    Camera camera;

    camera.SetPosition({24.0f, 20.0f, 70.0f});
    camera.Rotate(-0.25f, 0.0f);

    SDL_SetWindowRelativeMouseMode(window, true);

    constexpr float mouseSensitivity = 0.002f;
    constexpr float moveSpeed = 4.0f;
    constexpr float fastSpeed = 10.0f;

    // Uniform locations

    shader.Use();

    GLint viewLocation = glGetUniformLocation(
        shader.ID,
        "view"
    );

    GLint projectionLocation = glGetUniformLocation(
        shader.ID,
        "projection"
    );

    GLint textureLocation = glGetUniformLocation(
        shader.ID,
        "blockTexture"
    );

    glUniform1i(textureLocation, 0);

    // Timer

    Uint64 previousTime = SDL_GetPerformanceCounter();

    bool running = true;
    SDL_Event event;

    bool testBlockRemoved = false;

    while (running) {
        Uint64 currentTime = SDL_GetPerformanceCounter();

        float deltaTime =
            static_cast<float>(currentTime - previousTime) /
            static_cast<float>(SDL_GetPerformanceFrequency());

        previousTime = currentTime;

        // Events

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }

            if (
                event.type == SDL_EVENT_KEY_DOWN &&
                event.key.key == SDLK_B &&
                !event.key.repeat
            ) {
                testBlockRemoved = !testBlockRemoved;

                world.SetBlock(
                    8,
                    15,
                    8,
                    testBlockRemoved
                        ? BlockType::Dirt
                        : BlockType::Grass
                );
            }

            if (
                event.type == SDL_EVENT_KEY_DOWN &&
                event.key.key == SDLK_ESCAPE
            ) {
                running = false;
            }

            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                float mouseX =
                    static_cast<float>(event.motion.xrel);

                float mouseY =
                    static_cast<float>(event.motion.yrel);

                camera.Rotate(
                    -mouseY * mouseSensitivity,
                    mouseX * mouseSensitivity
                );
            }
        }

        // Keyboard

        const bool* keys = SDL_GetKeyboardState(nullptr);

        Vec3 forward = camera.GetForward();

        forward.y = 0.0f;
        forward = forward.Normalize();

        Vec3 worldUp{0.0f, 1.0f, 0.0f};

        Vec3 right = Vec3::Cross(
            camera.GetForward(),
            worldUp
        ).Normalize();

        Vec3 movement{};

        if (keys[SDL_SCANCODE_W])
            movement = movement + forward;

        if (keys[SDL_SCANCODE_S])
            movement = movement - forward;

        if (keys[SDL_SCANCODE_D])
            movement = movement + right;

        if (keys[SDL_SCANCODE_A])
            movement = movement - right;

        if (keys[SDL_SCANCODE_SPACE])
            movement.y += 1.0f;

        if (keys[SDL_SCANCODE_LCTRL])
            movement.y -= 1.0f;

        if (movement.Length() > 0.0f) {
            movement = movement.Normalize();

            float speed = keys[SDL_SCANCODE_LSHIFT]
                ? fastSpeed
                : moveSpeed;

            camera.Move(movement * speed * deltaTime);
        }

        // Window size

        int width = 0;
        int height = 0;

        SDL_GetWindowSizeInPixels(window, &width, &height);

        if (height <= 0 || width <= 0) {
            continue;
        }

        glViewport(0, 0, width, height);

        // Clear

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // Camera matrices

        Mat4 view = camera.GetViewMatrix();

        float aspectRatio =
            static_cast<float>(width) /
            static_cast<float>(height);

        Mat4 projection =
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

        // Update changed chunk meshes

        worldRenderer.Update(world);

        // Render world

        blockTexture.Bind(0);

        worldRenderer.Render();

        SDL_GL_SwapWindow(window);
    }

    // Cleanup

    worldRenderer.Destroy();
    blockTexture.Destroy();
    shader.Destroy();

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}