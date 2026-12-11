#pragma once

#include "domcore/error_message.h"
#include "domcore/service_registry.h"
#include "domcore/subcore.h"
#include "domcore/thread_controller.h"
#include "domcore/timer.h"
#include "domcore/error_system.h"
#include "domcore/update_context.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gamegg::core {

enum class DomCoreState {
    Created,
    Initializing,
    Running,
    Stopping,
    Stopped,
    Failed
};

class DomCore {
public:
    // workerCount == 0 selects an automatic shared-pool size.
    explicit DomCore(std::size_t workerCount = 0) noexcept
        : workerCount_(workerCount) {}
    ~DomCore();

    DomCore(const DomCore&) = delete;
    DomCore& operator=(const DomCore&) = delete;
    DomCore(DomCore&&) = delete;
    DomCore& operator=(DomCore&&) = delete;

    // Subcores may only be added while the core is in the Created state.
    bool AddSubcore(std::unique_ptr<ISubcore> subcore, ErrorMessage* error = nullptr);

    // Resolves dependencies and initializes all registered Subcores.
    bool Initialize(ErrorMessage* error = nullptr);

    // Updates Subcores in dependency order. Returns false if the core is not running
    // or if a Subcore throws during its update.
    bool Update(float deltaTime, ErrorMessage* error = nullptr);

    // Safe to call more than once.
    void Shutdown() noexcept;

    DomCoreState GetState() const noexcept {
        return state_;
    }

    std::uint64_t GetTickIndex() const noexcept {
        return timer_.GetTickIndex();
    }

    const Timer& GetTimer() const noexcept { return timer_; }
    ErrorSystem& Errors() noexcept { return errorSystem_; }
    const ErrorSystem& Errors() const noexcept { return errorSystem_; }

    ThreadController& Threads() noexcept {
        return threadController_;
    }

    const ThreadController& Threads() const noexcept {
        return threadController_;
    }

    ServiceRegistry& Services() noexcept {
        return services_;
    }

    const ServiceRegistry& Services() const noexcept {
        return services_;
    }

private:
    bool ResolveInitializationOrder(std::vector<std::size_t>& order,
                                    ErrorMessage* error) const;
    void ShutdownInitialized() noexcept;
    static void SetError(ErrorMessage* destination, ErrorCode code,
                         const std::string& source, const std::string& message);

    std::vector<std::unique_ptr<ISubcore>> subcores_;
    std::vector<std::size_t> initializationOrder_;
    std::vector<std::size_t> initializedSubcores_;

    std::size_t workerCount_ = 0;
    ThreadController threadController_;

    ServiceRegistry services_;
    ErrorSystem errorSystem_;
    SubcoreContext context_{services_, errorSystem_};
    Timer timer_;

    DomCoreState state_ = DomCoreState::Created;
};

} // namespace gamegg::core
