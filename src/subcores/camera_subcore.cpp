#include "subcores/camera_subcore.h"

#include "core/window.h"
#include "math/vec3.h"
#include "subcores/subcore_utils.h"

#include <SDL3/SDL.h>

using subcore_utils::Require;

bool CameraSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    auto* window = Require<Window>(context, error, GetId(), "Window");
    input = Require<Input>(context, error, GetId(), "Input");

    if (!window || !input) {
        return false;
    }

    camera.SetPosition({
        -1000000024.0,
        20.0,
        -1000000070.0
    });

    camera.Rotate(-0.25f, 0.0f);

    SDL_SetWindowRelativeMouseMode(
        window->GetSDLWindow(),
        true
    );

    context.Services().Provide(camera);

    return true;
}

void CameraSubcore::Update(const gamegg::core::UpdateContext& update) {
    const float deltaTime = update.deltaTime;

    // Mouse look

    const MouseInput& mouse = input->GetMouse();

    camera.Rotate(
        -mouse.GetDeltaY() * mouseSensitivity,
        mouse.GetDeltaX() * mouseSensitivity
    );

    // Movement

    const KeyboardInput& keyboard = input->GetKeyboard();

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

void CameraSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<Camera>();
    input = nullptr;
}
