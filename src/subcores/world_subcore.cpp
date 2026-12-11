#include "subcores/world_subcore.h"

#include <cstdint>

bool WorldSubcore::Run(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage&
) {
    constexpr std::int64_t TEST_CHUNK_X = -62500001;
    constexpr std::int64_t TEST_CHUNK_Z = -62500004;

    world.CreateTestWorld({
        TEST_CHUNK_X,
        0,
        TEST_CHUNK_Z
    });

    context.Services().Provide(world);

    return true;
}

void WorldSubcore::Shutdown(
    gamegg::core::SubcoreContext& context
) noexcept {
    context.Services().Remove<World>();
}
