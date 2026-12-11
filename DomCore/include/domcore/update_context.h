#pragma once

#include <cstdint>

namespace gamegg::core {

struct UpdateContext {
    float deltaTime = 0.0f;
    std::uint64_t tickIndex = 0;
};

} // namespace gamegg::core
