#include "subcores/world_renderer_subcore.h"

#include "subcores/resource_subcore.h"
#include "subcores/subcore_utils.h"

using subcore_utils::Require;

bool WorldRendererSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error
) {
    world = Require<World>(context, error, GetId(), "World");
    auto* blocks = Require<BlockResources>(
        context, error, GetId(), "BlockResources"
    );

    if (!world || !blocks) {
        return false;
    }

    worldRenderer.Build(*world, blocks->registry);
    built = true;

    context.Services().Provide(worldRenderer);

    return true;
}

void WorldRendererSubcore::Update(const gamegg::core::UpdateContext&) {
    worldRenderer.Update(*world);
}

void WorldRendererSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<WorldRenderer>();

    // GPU resources must be destroyed before the OpenGL context.

    if (built) {
        worldRenderer.Destroy();
        built = false;
    }

    world = nullptr;
}
