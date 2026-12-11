#pragma once

#include "domcore/update_context.h"

#include <cstdint>

namespace gamegg::core {

// DomCore's single clock. It advances exactly once per successful update tick.
class Timer {
public:
    UpdateContext Advance(float deltaTime) noexcept {
        UpdateContext context{deltaTime, tickIndex_};
        ++tickIndex_;
        return context;
    }
    std::uint64_t GetTickIndex() const noexcept { return tickIndex_; }
    void Reset() noexcept { tickIndex_ = 0; }
private:
    std::uint64_t tickIndex_ = 0;
};

} // namespace gamegg::core
