#include "domcore/dom_core.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <functional>
#include <unordered_map>
#include <utility>

namespace gamegg::core {

DomCore::~DomCore() {
    Shutdown();
}

void DomCore::SetError(ErrorMessage* destination, ErrorCode code,
                       const std::string& source, const std::string& message) {
    if (destination != nullptr) {
        destination->Set(code, source, message);
    }
}

bool DomCore::AddSubcore(std::unique_ptr<ISubcore> subcore, ErrorMessage* error) {
    if (error != nullptr) error->Clear();
    if (state_ != DomCoreState::Created) {
        SetError(error, ErrorCode::InvalidState, "DomCore",
                 "Subcores can only be added before DomCore initialization.");
        return false;
    }

    if (!subcore) {
        SetError(error, ErrorCode::InvalidArgument, "DomCore",
                 "Cannot register a null Subcore.");
        return false;
    }

    const std::string id = subcore->GetId();
    if (id.empty()) {
        SetError(error, ErrorCode::InvalidArgument, "DomCore",
                 "A Subcore ID cannot be empty.");
        return false;
    }

    const auto duplicate = std::find_if(
        subcores_.begin(),
        subcores_.end(),
        [&id](const std::unique_ptr<ISubcore>& existing) {
            return existing->GetId() == id;
        }
    );

    if (duplicate != subcores_.end()) {
        SetError(error, ErrorCode::DuplicateSubcore, id,
                 "Duplicate Subcore ID: " + id);
        return false;
    }

    subcores_.push_back(std::move(subcore));
    return true;
}

bool DomCore::ResolveInitializationOrder(std::vector<std::size_t>& order,
                                         ErrorMessage* error) const {
    const std::size_t count = subcores_.size();
    std::unordered_map<std::string, std::size_t> indexById;
    indexById.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        indexById.emplace(subcores_[i]->GetId(), i);
    }

    // 0 = not visited, 1 = currently visiting, 2 = complete.
    std::vector<unsigned char> marks(count, 0);
    order.clear();
    order.reserve(count);

    std::function<bool(std::size_t)> visit = [&](std::size_t index) {
        if (marks[index] == 2) {
            return true;
        }

        if (marks[index] == 1) {
            const std::string id = subcores_[index]->GetId();
            SetError(error, ErrorCode::DependencyCycle, id,
                     "Subcore dependency cycle detected at: " + id);
            return false;
        }

        marks[index] = 1;

        const std::string currentId = subcores_[index]->GetId();
        std::vector<std::string> dependencies;
        try {
            dependencies = subcores_[index]->GetDependencies();
        } catch (const std::exception& exception) {
            SetError(error, ErrorCode::DependencyResolutionFailed, currentId,
                     "Subcore '" + currentId +
                     "' threw while providing dependencies: " + exception.what());
            return false;
        } catch (...) {
            SetError(error, ErrorCode::DependencyResolutionFailed, currentId,
                     "Subcore '" + currentId +
                     "' threw an unknown exception while providing dependencies.");
            return false;
        }

        for (const std::string& dependencyId : dependencies) {
            const auto dependency = indexById.find(dependencyId);
            if (dependency == indexById.end()) {
                const std::string id = subcores_[index]->GetId();
                SetError(error, ErrorCode::MissingDependency, id,
                         "Missing dependency '" + dependencyId +
                         "' required by Subcore '" + id + "'.");
                return false;
            }

            if (!visit(dependency->second)) {
                return false;
            }
        }

        marks[index] = 2;
        order.push_back(index);
        return true;
    };

    // Iterating in registration order makes otherwise-independent ordering predictable.
    for (std::size_t i = 0; i < count; ++i) {
        if (!visit(i)) {
            order.clear();
            return false;
        }
    }

    return true;
}

bool DomCore::Initialize(ErrorMessage* error) {
    if (error != nullptr) error->Clear();
    if (state_ != DomCoreState::Created) {
        SetError(error, ErrorCode::InvalidState, "DomCore",
                 "DomCore can only be initialized once.");
        return false;
    }

    state_ = DomCoreState::Initializing;

    try {
        if (!ResolveInitializationOrder(initializationOrder_, error)) {
            state_ = DomCoreState::Failed;
            return false;
        }
    } catch (const std::exception& exception) {
        SetError(error, ErrorCode::DependencyResolutionFailed, "DomCore",
                 std::string("Exception while resolving Subcore dependencies: ") +
                 exception.what());
        state_ = DomCoreState::Failed;
        return false;
    } catch (...) {
        SetError(error, ErrorCode::DependencyResolutionFailed, "DomCore",
                 "Unknown exception while resolving Subcore dependencies.");
        state_ = DomCoreState::Failed;
        return false;
    }

    if (!threadController_.Start(workerCount_, error)) {
        state_ = DomCoreState::Failed;
        return false;
    }

    errorSystem_.Clear();
    if (!services_.Provide(threadController_) || !services_.Provide(errorSystem_)) {
        SetError(error, ErrorCode::InvalidState, "DomCore",
                 "Failed to publish ThreadController service.");
        threadController_.Shutdown();
        state_ = DomCoreState::Failed;
        return false;
    }

    for (const std::size_t index : initializationOrder_) {
        ISubcore& subcore = *subcores_[index];
        const std::string id = subcore.GetId();

        bool initialized = false;
        errorSystem_.Clear();
        try {
            ErrorMessage subcoreError;
            initialized = subcore.Run(context_, subcoreError);
            if (subcoreError.HasError()) errorSystem_.Report(subcoreError);
            if (!initialized || errorSystem_.HasError()) {
                initialized = false;
                if (subcoreError.HasError()) {
                    errorSystem_.Report(subcoreError);
                    SetError(error, subcoreError.code, id, subcoreError.message);
                } else if (errorSystem_.HasError()) {
                    SetError(error, errorSystem_.LastError().code, id,
                             errorSystem_.LastError().message);
                }
            }
        } catch (const std::exception& exception) {
            SetError(error, ErrorCode::InitializationFailed, id,
                     "Subcore '" + id + "' threw during initialization: " +
                     exception.what());
        } catch (...) {
            SetError(error, ErrorCode::InitializationFailed, id,
                     "Subcore '" + id +
                     "' threw an unknown exception during initialization.");
        }

        if (!initialized) {
            if (error == nullptr || !error->HasError()) {
                SetError(error, ErrorCode::InitializationFailed, id,
                         "SubCore [" + id + "] don't work.");
            }

            // Stop and join all asynchronous work before Subcores release resources.
            threadController_.Shutdown();
            subcore.Shutdown(context_);
            ShutdownInitialized();
            services_.Clear();
            state_ = DomCoreState::Failed;
            return false;
        }

        initializedSubcores_.push_back(index);
    }

    state_ = DomCoreState::Running;
    return true;
}

bool DomCore::Update(float deltaTime, ErrorMessage* error) {
    if (error != nullptr) error->Clear();
    if (state_ != DomCoreState::Running) {
        SetError(error, ErrorCode::InvalidState, "DomCore",
                 "DomCore::Update requires the Running state.");
        return false;
    }

    if (!std::isfinite(deltaTime) || deltaTime < 0.0f) {
        SetError(error, ErrorCode::InvalidArgument, "DomCore",
                 "deltaTime must be finite and cannot be negative.");
        return false;
    }

    const UpdateContext updateContext = timer_.Advance(deltaTime);

    for (const std::size_t index : initializationOrder_) {
        ISubcore& subcore = *subcores_[index];
        const std::string id = subcore.GetId();

        try {
            subcore.Update(updateContext);
        } catch (const std::exception& exception) {
            SetError(error, ErrorCode::UpdateFailed, id,
                     "Subcore '" + id + "' threw during update: " + exception.what());
            threadController_.Shutdown();
            ShutdownInitialized();
            services_.Clear();
            state_ = DomCoreState::Failed;
            return false;
        } catch (...) {
            SetError(error, ErrorCode::UpdateFailed, id,
                     "Subcore '" + id + "' threw an unknown exception during update.");
            threadController_.Shutdown();
            ShutdownInitialized();
            services_.Clear();
            state_ = DomCoreState::Failed;
            return false;
        }
    }

    return true;
}

void DomCore::ShutdownInitialized() noexcept {
    for (auto it = initializedSubcores_.rbegin();
         it != initializedSubcores_.rend();
         ++it) {
        subcores_[*it]->Shutdown(context_);
    }

    initializedSubcores_.clear();
}

void DomCore::Shutdown() noexcept {
    if (state_ == DomCoreState::Stopped ||
        state_ == DomCoreState::Created) {
        if (state_ == DomCoreState::Created) {
            state_ = DomCoreState::Stopped;
        }
        return;
    }

    if (state_ == DomCoreState::Stopping) {
        return;
    }

    state_ = DomCoreState::Stopping;
    threadController_.Shutdown();
    ShutdownInitialized();
    services_.Clear();
    state_ = DomCoreState::Stopped;
}

} // namespace gamegg::core
