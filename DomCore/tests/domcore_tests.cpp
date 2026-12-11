#include "domcore/dom_core.h"
#include "domcore/error_message.h"

#include <atomic>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <string>
#include <utility>
#include <vector>

namespace {

using gamegg::core::DomCore;
using gamegg::core::DomCoreState;
using gamegg::core::ErrorCode;
using gamegg::core::ErrorMessage;
using gamegg::core::ISubcore;
using gamegg::core::SubcoreContext;
using gamegg::core::UpdateContext;

struct TestResult {
    int passed = 0;
    int failed = 0;
};

class RecordingSubcore final : public ISubcore {
public:
    RecordingSubcore(std::string id,
                     std::vector<std::string>& log,
                     std::vector<std::string> dependencies = {},
                     bool initializeResult = true)
        : id_(std::move(id)),
          log_(log),
          dependencies_(std::move(dependencies)),
          initializeResult_(initializeResult) {}

    std::string GetId() const override { return id_; }
    std::vector<std::string> GetDependencies() const override {
        if (throwFromDependencies_) {
            throw std::runtime_error("dependency provider failed");
        }
        return dependencies_;
    }

    bool Run(SubcoreContext&, ErrorMessage&) override {
        log_.push_back("init:" + id_);
        return initializeResult_;
    }

    void Update(const UpdateContext&) override {
        log_.push_back("update:" + id_);
    }

    void Shutdown(SubcoreContext&) noexcept override {
        log_.push_back("shutdown:" + id_);
    }

    bool throwFromDependencies_ = false;

private:
    std::string id_;
    std::vector<std::string>& log_;
    std::vector<std::string> dependencies_;
    bool initializeResult_;
};


class ThrowingUpdateSubcore final : public ISubcore {
public:
    explicit ThrowingUpdateSubcore(std::vector<std::string>& log) : log_(log) {}
    std::string GetId() const override { return "throwing_update"; }
    bool Run(SubcoreContext&, ErrorMessage&) override {
        log_.push_back("init:throwing_update");
        return true;
    }
    void Update(const UpdateContext&) override {
        throw std::runtime_error("update failed");
    }
    void Shutdown(SubcoreContext&) noexcept override {
        log_.push_back("shutdown:throwing_update");
    }
private:
    std::vector<std::string>& log_;
};

class ThrowingDependenciesSubcore final : public ISubcore {
public:
    std::string GetId() const override { return "throws_dependencies"; }
    std::vector<std::string> GetDependencies() const override {
        throw std::runtime_error("dependency provider failed");
    }
    bool Run(SubcoreContext&, ErrorMessage&) override { return true; }
    void Update(const UpdateContext&) override {}
    void Shutdown(SubcoreContext&) noexcept override {}
};

void Check(TestResult& result, const std::string& name,
           const std::function<bool(std::string&)>& test) {
    std::string detail;
    try {
        if (test(detail)) {
            ++result.passed;
            std::cout << "[PASS] " << name << '\n';
        } else {
            ++result.failed;
            std::cout << "[FAIL] " << name;
            if (!detail.empty()) std::cout << ": " << detail;
            std::cout << '\n';
        }
    } catch (const std::exception& exception) {
        ++result.failed;
        std::cout << "[FAIL] " << name << ": unexpected exception: "
                  << exception.what() << '\n';
    } catch (...) {
        ++result.failed;
        std::cout << "[FAIL] " << name << ": unexpected unknown exception\n";
    }
}

bool Contains(const std::string& value, const std::string& fragment) {
    return value.find(fragment) != std::string::npos;
}

} // namespace

int main() {
    TestResult result;

    Check(result, "all Subcores receive one shared tick and deltaTime",
        [](std::string& detail) {
            struct TickProbe final : ISubcore {
                TickProbe(std::string id, std::vector<UpdateContext>& seen)
                    : id_(std::move(id)), seen_(seen) {}
                std::string GetId() const override { return id_; }
                bool Run(SubcoreContext&, ErrorMessage&) override { return true; }
                void Update(const UpdateContext& context) override { seen_.push_back(context); }
                void Shutdown(SubcoreContext&) noexcept override {}
                std::string id_;
                std::vector<UpdateContext>& seen_;
            };
            DomCore core;
            std::vector<UpdateContext> first, second;
            core.AddSubcore(std::make_unique<TickProbe>("first", first));
            core.AddSubcore(std::make_unique<TickProbe>("second", second));
            ErrorMessage error;
            if (!core.Initialize(&error) ||
                !core.Update(0.025f, &error) ||
                !core.Update(0.050f, &error)) {
                detail = "runtime failed: " + error.message;
                return false;
            }
            core.Shutdown();
            if (first.size() != 2 || second.size() != 2 ||
                first[0].tickIndex != 0 || second[0].tickIndex != 0 ||
                first[1].tickIndex != 1 || second[1].tickIndex != 1 ||
                first[0].deltaTime != second[0].deltaTime ||
                first[1].deltaTime != second[1].deltaTime ||
                first[0].deltaTime != 0.025f || first[1].deltaTime != 0.050f ||
                core.GetTickIndex() != 2) {
                detail = "Subcores did not receive identical shared tick contexts";
                return false;
            }
            return true;
        });

    Check(result, "Run failure is reported through the shared ErrorSystem", 
        [](std::string& detail) {
            class FailingSubcore final : public ISubcore {
            public:
                std::string GetId() const override { return "broken_system"; }
                bool Run(SubcoreContext& context, ErrorMessage&) override {
                    context.Errors().Report(ErrorCode::InitializationFailed,
                                            GetId(), "startup check failed");
                    return false;
                }
                void Update(const UpdateContext&) override {}
                void Shutdown(SubcoreContext&) noexcept override {}
            };
            DomCore core;
            core.AddSubcore(std::make_unique<FailingSubcore>());
            ErrorMessage error;
            if (core.Initialize(&error)) {
                detail = "failing Subcore unexpectedly initialized";
                return false;
            }
            if (error.code != ErrorCode::InitializationFailed ||
                error.source != "broken_system" ||
                !Contains(error.message, "startup check failed") ||
                !core.Errors().HasError()) {
                detail = "shared error was not forwarded consistently";
                return false;
            }
            return true;
        });

    Check(result, "failed initialization rolls back in reverse order",
        [](std::string& detail) {
            DomCore core;
            std::vector<std::string> log;
            core.AddSubcore(std::make_unique<RecordingSubcore>("first", log));
            core.AddSubcore(std::make_unique<RecordingSubcore>("second", log,
                                                               std::vector<std::string>{"first"}, false));
            ErrorMessage error;
            const bool initialized = core.Initialize(&error);
            const std::vector<std::string> expected{
                "init:first", "init:second", "shutdown:second", "shutdown:first"
            };
            if (initialized || core.GetState() != DomCoreState::Failed || log != expected) {
                detail = "unexpected state or cleanup order; error=" + error.message;
                return false;
            }
            return true;
        });

    Check(result, "missing dependency fails before any initialization",
        [](std::string& detail) {
            DomCore core;
            std::vector<std::string> log;
            core.AddSubcore(std::make_unique<RecordingSubcore>("consumer", log,
                                                               std::vector<std::string>{"missing"}));
            ErrorMessage error;
            const bool initialized = core.Initialize(&error);
            if (initialized || !log.empty() || core.GetState() != DomCoreState::Failed ||
                error.code != ErrorCode::MissingDependency) {
                detail = "missing dependency was not rejected cleanly; error=" + error.message;
                return false;
            }
            return true;
        });

    Check(result, "dependency cycle is detected before initialization",
        [](std::string& detail) {
            DomCore core;
            std::vector<std::string> log;
            core.AddSubcore(std::make_unique<RecordingSubcore>("alpha", log,
                                                               std::vector<std::string>{"beta"}));
            core.AddSubcore(std::make_unique<RecordingSubcore>("beta", log,
                                                               std::vector<std::string>{"alpha"}));
            ErrorMessage error;
            const bool initialized = core.Initialize(&error);
            if (initialized || !log.empty() || core.GetState() != DomCoreState::Failed ||
                error.code != ErrorCode::DependencyCycle) {
                detail = "cycle was not rejected cleanly; error=" + error.message;
                return false;
            }
            return true;
        });

    Check(result, "exception during dependency resolution is contained",
        [](std::string& detail) {
            DomCore core;
            core.AddSubcore(std::make_unique<ThrowingDependenciesSubcore>());
            ErrorMessage error;
            bool initialized = false;
            try {
                initialized = core.Initialize(&error);
            } catch (...) {
                detail = "exception escaped Initialize";
                return false;
            }
            if (initialized || core.GetState() != DomCoreState::Failed ||
                error.code != ErrorCode::DependencyResolutionFailed ||
                !Contains(error.message, "dependency provider failed")) {
                detail = "unexpected result or missing diagnostic; error=" + error.message;
                return false;
            }
            return true;
        });

    Check(result, "update exception shuts down the runtime",
        [](std::string& detail) {
            DomCore core;
            std::vector<std::string> log;
            core.AddSubcore(std::make_unique<RecordingSubcore>("provider", log));
            core.AddSubcore(std::make_unique<ThrowingUpdateSubcore>(log));
            ErrorMessage error;
            if (!core.Initialize(&error)) {
                detail = "initialization failed: " + error.message;
                return false;
            }
            if (core.Update(1.0f / 60.0f, &error) ||
                core.GetState() != DomCoreState::Failed ||
                error.code != ErrorCode::UpdateFailed ||
                !Contains(error.message, "update failed")) {
                detail = "update failure was not reported; error=" + error.message;
                return false;
            }
            const std::vector<std::string> expected{
                "init:provider", "init:throwing_update", "update:provider",
                "shutdown:throwing_update", "shutdown:provider"
            };
            if (log != expected) {
                detail = "runtime cleanup order was incorrect";
                return false;
            }
            core.Shutdown();
            core.Shutdown();
            return core.GetState() == DomCoreState::Stopped;
        });

    Check(result, "same instance is one-shot; a fresh instance can start",
        [](std::string& detail) {
            std::vector<std::string> log;
            DomCore first;
            first.AddSubcore(std::make_unique<RecordingSubcore>("system", log));
            ErrorMessage error;
            if (!first.Initialize(&error)) {
                detail = "first initialization failed: " + error.message;
                return false;
            }
            first.Shutdown();
            if (first.Initialize(&error) || error.code != ErrorCode::InvalidState ||
                !Contains(error.message, "only be initialized once")) {
                detail = "same instance unexpectedly restarted or returned wrong error";
                return false;
            }

            DomCore second;
            second.AddSubcore(std::make_unique<RecordingSubcore>("system", log));
            if (!second.Initialize(&error)) {
                detail = "fresh instance could not start: " + error.message;
                return false;
            }
            second.Shutdown();
            return true;
        });



    Check(result, "thread pool executes tasks and returns results",
        [](std::string& detail) {
            gamegg::core::ThreadController threads;
            ErrorMessage error;
            if (!threads.Start(2, &error)) {
                detail = "could not start pool: " + error.message;
                return false;
            }
            auto value = threads.Submit([]() { return 40 + 2; });
            auto voidTask = threads.Submit([]() {});
            voidTask.get();
            const bool valid = value.get() == 42 && threads.GetWorkerCount() == 2;
            threads.Shutdown();
            if (!valid) detail = "pool returned an unexpected result or worker count";
            return valid && !threads.IsRunning();
        });

    Check(result, "thread-pool task exceptions are delivered through futures",
        [](std::string& detail) {
            gamegg::core::ThreadController threads;
            ErrorMessage error;
            if (!threads.Start(1, &error)) {
                detail = "could not start pool: " + error.message;
                return false;
            }
            auto task = threads.Submit([]() -> int {
                throw std::runtime_error("pool task failed");
            });
            bool caught = false;
            try { (void)task.get(); }
            catch (const std::runtime_error& exception) {
                caught = std::string(exception.what()) == "pool task failed";
            }
            threads.Shutdown();
            if (!caught) detail = "task exception was not propagated by future";
            return caught;
        });

    Check(result, "dedicated Subcore thread supports cooperative stop and join",
        [](std::string& detail) {
            gamegg::core::ThreadController threads;
            ErrorMessage error;
            if (!threads.Start(1, &error)) {
                detail = "could not start controller: " + error.message;
                return false;
            }
            std::atomic<bool> exited{false};
            const auto handle = threads.CreateThread(
                "test_subcore", "test_worker",
                [&exited](const gamegg::core::ThreadStopToken& token) {
                    while (!token.StopRequested()) std::this_thread::yield();
                    exited.store(true, std::memory_order_release);
                }, &error);
            if (!handle) {
                detail = "could not create dedicated thread: " + error.message;
                threads.Shutdown();
                return false;
            }
            threads.RequestStopOwnedThreads("test_subcore");
            threads.JoinOwnedThreads("test_subcore");
            const bool stopped = exited.load(std::memory_order_acquire);
            threads.Shutdown();
            if (!stopped) detail = "owned thread did not observe stop request";
            return stopped;
        });

    Check(result, "dedicated thread exceptions are stored as ErrorMessage",
        [](std::string& detail) {
            gamegg::core::ThreadController threads;
            ErrorMessage error;
            if (!threads.Start(1, &error)) {
                detail = "could not start controller: " + error.message;
                return false;
            }
            const auto handle = threads.CreateThread(
                "failing_subcore", "failing_worker",
                [](const gamegg::core::ThreadStopToken&) {
                    throw std::runtime_error("dedicated task failed");
                }, &error);
            if (!handle || !threads.JoinThread(handle, &error)) {
                detail = "could not create/join dedicated thread: " + error.message;
                threads.Shutdown();
                return false;
            }
            ErrorMessage threadError;
            const bool hasError = threads.GetThreadError(handle, threadError);
            threads.Shutdown();
            if (!hasError || threadError.code != ErrorCode::DedicatedThreadFailed ||
                !Contains(threadError.message, "dedicated task failed")) {
                detail = "dedicated thread failure was not retained";
                return false;
            }
            return true;
        });

    Check(result, "DomCore joins owned threads before Subcore shutdown",
        [](std::string& detail) {
            class ThreadUsingSubcore final : public ISubcore {
            public:
                std::string GetId() const override { return "thread_user"; }
                bool Run(SubcoreContext& context, ErrorMessage&) override {
                    auto* threads = context.Services().Get<gamegg::core::ThreadController>();
                    if (threads == nullptr) return false;
                    handle_ = threads->CreateThread(
                        GetId(), "lifecycle_worker",
                        [this](const gamegg::core::ThreadStopToken& token) {
                            while (!token.StopRequested()) std::this_thread::yield();
                            exited_.store(true, std::memory_order_release);
                        });
                    return static_cast<bool>(handle_);
                }
                void Update(const UpdateContext&) override {}
                void Shutdown(SubcoreContext&) noexcept override {
                    shutdownSawExited_ = exited_.load(std::memory_order_acquire);
                }
                std::atomic<bool> exited_{false};
                bool shutdownSawExited_ = false;
                gamegg::core::ThreadHandle handle_;
            };

            auto subcore = std::make_unique<ThreadUsingSubcore>();
            ThreadUsingSubcore* raw = subcore.get();
            DomCore core(2);
            if (!core.AddSubcore(std::move(subcore))) {
                detail = "could not add test Subcore";
                return false;
            }
            ErrorMessage error;
            if (!core.Initialize(&error)) {
                detail = "initialization failed: " + error.message;
                return false;
            }
            core.Shutdown();
            if (!raw->shutdownSawExited_) {
                detail = "Subcore shutdown ran before its dedicated thread was joined";
                return false;
            }
            return true;
        });



    Check(result, "thread-pool shutdown drains tasks already in the queue",
        [](std::string& detail) {
            gamegg::core::ThreadController threads;
            ErrorMessage error;
            if (!threads.Start(2, &error)) {
                detail = "could not start pool: " + error.message;
                return false;
            }
            std::atomic<int> completed{0};
            std::vector<std::future<void>> futures;
            for (int i = 0; i < 32; ++i) {
                futures.push_back(threads.Submit([&completed]() {
                    completed.fetch_add(1, std::memory_order_relaxed);
                }));
            }
            threads.Shutdown();
            for (auto& future : futures) future.get();
            if (completed.load(std::memory_order_relaxed) != 32) {
                detail = "some queued tasks were abandoned during shutdown";
                return false;
            }
            return true;
        });

    std::cout << "\nTests: " << result.passed << " passed, "
              << result.failed << " failed\n";
    return result.failed == 0 ? 0 : 1;
}
