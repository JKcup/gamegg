#include "subcores/interaction_subcore.h"

#include "subcores/subcore_utils.h"

#include <SDL3/SDL.h>

#include <cstdint>

using subcore_utils::Require;

bool InteractionSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    input = Require<Input>(context, error, GetId(), "Input");
    camera = Require<Camera>(context, error, GetId(), "Camera");
    world = Require<World>(context, error, GetId(), "World");

    if (!input || !camera || !world) {
        return false;
    }

    context.Services().Provide(raycastResult);

    return true;
}

void InteractionSubcore::Update(const gamegg::core::UpdateContext&) {
    // Test block

    if (input->GetKeyboard().WasKeyPressed(SDL_SCANCODE_B)) {
        testBlockRemoved = !testBlockRemoved;

        world->SetBlock(
            8,
            15,
            8,
            testBlockRemoved
                ? BlockType::Air
                : BlockType::Grass
        );
    }

    UpdateRaycast();
    UpdateWorldInteraction();
}

void InteractionSubcore::UpdateRaycast() {
    const Ray ray(
        camera->GetPosition(),
        camera->GetForward()
    );

    raycastResult = Raycast::Cast(
        *world,
        ray,
        raycastDistance
    );
}

void InteractionSubcore::UpdateWorldInteraction() {
    const MouseInput& mouse = input->GetMouse();

    // Удаление блока

    if (mouse.WasButtonPressed(SDL_BUTTON_LEFT)) {
        if (raycastResult.hit) {
            const DVec3& position =
                raycastResult.blockPosition;

            world->SetBlock(
                static_cast<std::int64_t>(position.x),
                static_cast<std::int64_t>(position.y),
                static_cast<std::int64_t>(position.z),
                BlockType::Air
            );
        }
    }

    // Установка блока

    if (mouse.WasButtonPressed(SDL_BUTTON_RIGHT)) {
        if (!raycastResult.hit) {
            return;
        }

        const DVec3& previous =
            raycastResult.previousPosition;

        const DVec3& target =
            raycastResult.blockPosition;

        if (
            previous.x == target.x &&
            previous.y == target.y &&
            previous.z == target.z
        ) {
            return;
        }

        world->SetBlock(
            static_cast<std::int64_t>(previous.x),
            static_cast<std::int64_t>(previous.y),
            static_cast<std::int64_t>(previous.z),
            BlockType::Stone
        );
    }
}

void InteractionSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<RaycastResult>();
    input = nullptr;
    camera = nullptr;
    world = nullptr;
}
