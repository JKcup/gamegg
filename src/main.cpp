
#include <SDL3/SDL.h>
#include <glad/gl.h>

#include <iostream>
#include <string>

#include "render/shader.h"
#include "render/cube_mesh.h"
#include "render/camera.h"
#include "math/vec3.h"

const std::string vertexShader = R"(
#version 330 core

layout(location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
}
)";

const std::string fragmentShader = R"(
#version 330 core

out vec4 FragColor;

void main() {
    FragColor = vec4(0.2, 0.8, 0.3, 1.0);
}
)";

int main() {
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

    if (!gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress)) {
        std::cerr << "GLAD initialization failed\n";

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    glEnable(GL_DEPTH_TEST);

    Shader shader;

    if (!shader.Create(vertexShader, fragmentShader)) {
        std::cerr << "Failed to create shader\n";

        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    // Геометрия куба

    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(CubeMesh::vertices),
        CubeMesh::vertices,
        GL_STATIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(CubeMesh::indices),
        CubeMesh::indices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    // Камера

    Camera camera;

    camera.SetPosition({0.5f, 0.5f, 3.5f});

    // Захватываем мышь для управления камерой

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

    // Таймер

    Uint64 previousTime = SDL_GetPerformanceCounter();

    bool running = true;
    SDL_Event event;

    while (running) {
        // Delta time

        Uint64 currentTime = SDL_GetPerformanceCounter();

        float deltaTime =
            static_cast<float>(currentTime - previousTime) /
            static_cast<float>(SDL_GetPerformanceFrequency());

        previousTime = currentTime;

        // События

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN &&
                event.key.key == SDLK_ESCAPE) {
                running = false;
            }

            // Поворот камеры мышью

            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                float mouseX = static_cast<float>(event.motion.xrel);
                float mouseY = static_cast<float>(event.motion.yrel);

                camera.Rotate(
                    -mouseY * mouseSensitivity,
                    mouseX * mouseSensitivity
                );
            }
        }

        // Клавиатура

        const bool* keys = SDL_GetKeyboardState(nullptr);

        Vec3 forward = camera.GetForward();

        // Горизонтальное направление движения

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

        // Нормализация нужна, чтобы диагональное движение
        // не было быстрее обычного.

        if (movement.Length() > 0.0f) {
            movement = movement.Normalize();

            float speed = keys[SDL_SCANCODE_LSHIFT]
                ? fastSpeed
                : moveSpeed;

            camera.Move(movement * speed * deltaTime);
        }

        // Размер окна

        int width = 0;
        int height = 0;

        SDL_GetWindowSizeInPixels(window, &width, &height);

        if (height <= 0 || width <= 0)
            continue;

        glViewport(0, 0, width, height);

        // Очистка кадра

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // Матрицы камеры

        Mat4 view = camera.GetViewMatrix();

        float aspectRatio =
            static_cast<float>(width) /
            static_cast<float>(height);

        Mat4 projection =
            camera.GetProjectionMatrix(aspectRatio);

        // Передача матриц GPU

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

        // Отрисовка

        glBindVertexArray(VAO);

        glDrawElements(
            GL_TRIANGLES,
            36,
            GL_UNSIGNED_INT,
            nullptr
        );

        SDL_GL_SwapWindow(window);
    }

    // Очистка ресурсов

    shader.Destroy();

    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}
