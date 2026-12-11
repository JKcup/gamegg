#pragma once

#include "domcore/error_message.h"

namespace gamegg::core {

// One shared error-reporting endpoint owned by DomCore and exposed to every Subcore.
class ErrorSystem {
public:
    void Report(const ErrorMessage& error) { lastError_ = error; }
    void Report(ErrorCode code, const std::string& source, const std::string& message) {
        lastError_.Set(code, source, message);
    }
    const ErrorMessage& LastError() const noexcept { return lastError_; }
    bool HasError() const noexcept { return lastError_.HasError(); }
    void Clear() noexcept { lastError_.Clear(); }
private:
    ErrorMessage lastError_;
};

} // namespace gamegg::core
