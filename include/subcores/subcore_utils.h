#pragma once

#include "domcore/subcore.h"

#include <string>

// Small helpers shared by every Subcore of the game.
namespace subcore_utils {

// Fills `error` and returns false, so Run() can simply `return Fail(...)`.
inline bool Fail(
    gamegg::core::ErrorMessage& error,
    gamegg::core::ErrorCode code,
    const std::string& owner,
    const std::string& message
) {
    error.Set(code, owner, message);
    return false;
}

// Looks up a service published by a dependency. Returns nullptr and fills
// `error` (MissingDependency) if the service is not registered.
template <typename T>
T* Require(
    gamegg::core::SubcoreContext& context,
    gamegg::core::ErrorMessage& error,
    const std::string& owner,
    const char* serviceName
) {
    T* service = context.Services().Get<T>();

    if (!service) {
        error.Set(
            gamegg::core::ErrorCode::MissingDependency,
            owner,
            std::string("Required service is missing: ") + serviceName
        );
    }

    return service;
}

} // namespace subcore_utils
