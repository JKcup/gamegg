#include "domcore/dom_core.h"
#include "domcore/error_message.h"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

struct MessageService {
    void Print(const std::string& message) const {
        std::cout << message << '\n';
    }
};

class FoundationSubcore final : public gamegg::core::ISubcore {
public:
    std::string GetId() const override {
        return "foundation";
    }

    bool Run(gamegg::core::SubcoreContext& context, gamegg::core::ErrorMessage& error) override {
        if (!context.Services().Provide<MessageService>(messages_)) {
            error.Set(gamegg::core::ErrorCode::InitializationFailed, GetId(),
                      "MessageService is already registered.");
            return false;
        }

        messages_.Print("[Foundation] initialized");
        return true;
    }

    void Update(const gamegg::core::UpdateContext& update) override {
        (void)update;
    }

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override {
        messages_.Print("[Foundation] shutdown");
        context.Services().Remove<MessageService>();
    }

private:
    MessageService messages_;
};

class ExampleGameplaySubcore final : public gamegg::core::ISubcore {
public:
    std::string GetId() const override {
        return "example_gameplay";
    }

    std::vector<std::string> GetDependencies() const override {
        return {"foundation"};
    }

    bool Run(gamegg::core::SubcoreContext& context, gamegg::core::ErrorMessage& error) override {
        auto* messages = context.Services().Get<MessageService>();
        if (messages == nullptr) {
            error.Set(gamegg::core::ErrorCode::MissingDependency, GetId(),
                      "Foundation service is unavailable.");
            return false;
        }

        messages->Print("[Gameplay] initialized after foundation");
        return true;
    }

    void Update(const gamegg::core::UpdateContext& update) override {
        if (update.tickIndex == 0) {
            std::cout << "[Gameplay] first update, deltaTime = "
                      << update.deltaTime << '\n';
        }
    }

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override {
        if (auto* messages = context.Services().Get<MessageService>()) {
            messages->Print("[Gameplay] shutdown before foundation");
        }
    }
};

} // namespace

int main() {
    gamegg::core::DomCore core;
    gamegg::core::ErrorMessage error;

    if (!core.AddSubcore(std::make_unique<ExampleGameplaySubcore>(), &error) ||
        !core.AddSubcore(std::make_unique<FoundationSubcore>(), &error)) {
        std::cerr << "Registration failed: " << error.message << '\n';
        return 1;
    }

    // Deliberately register gameplay first: dependency resolution still initializes
    // foundation before gameplay.
    if (!core.Initialize(&error)) {
        std::cerr << "Initialization failed: " << error.message << '\n';
        return 1;
    }

    for (int tick = 0; tick < 3; ++tick) {
        if (!core.Update(1.0f / 60.0f, &error)) {
            std::cerr << "Update failed: " << error.message << '\n';
            return 1;
        }
    }

    core.Shutdown();
    return 0;
}
