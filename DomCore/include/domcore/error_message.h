#pragma once

#include <string>
#include <utility>

namespace gamegg::core {

enum class ErrorCode {
    None = 0,
    InvalidState,
    InvalidArgument,
    DuplicateSubcore,
    MissingDependency,
    DependencyCycle,
    DependencyResolutionFailed,
    InitializationFailed,
    UpdateFailed,
    ThreadStartFailed,
    ThreadJoinFailed,
    DedicatedThreadFailed
};

// A structured diagnostic produced by DomCore or one of its operations.
// It stores information only; logging, displaying, and recovery are handled by the caller.
struct ErrorMessage {
    ErrorCode code = ErrorCode::None;
    std::string source;
    std::string message;

    bool HasError() const noexcept {
        return code != ErrorCode::None;
    }

    explicit operator bool() const noexcept {
        return HasError();
    }

    void Clear() noexcept {
        code = ErrorCode::None;
        source.clear();
        message.clear();
    }

    void Set(ErrorCode newCode, std::string newSource, std::string newMessage) {
        code = newCode;
        source = std::move(newSource);
        message = std::move(newMessage);
    }
};

} // namespace gamegg::core
