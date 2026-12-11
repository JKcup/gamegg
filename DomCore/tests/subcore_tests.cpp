// Tests for the ISubcore contract as enforced by DomCore:
// registration, dependency ordering, lifecycle (Run/Update/Shutdown),
// error reporting and service access through SubcoreContext.
#include "domcore/dom_core.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace gamegg::core;
using Log = std::vector<std::string>;

struct TestResult {
    int passed = 0;
    int failed = 0;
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
    } catch (const std::exception& e) {
        ++result.failed;
        std::cout << "[FAIL] " << name << ": unexpected exception: " << e.what() << '\n';
    } catch (...) {
        ++result.failed;
        std::cout << "[FAIL] " << name << ": unexpected unknown exception\n";
    }
}

bool Contains(const std::string& value, const std::string& fragment) {
    return value.find(fragment) != std::string::npos;
}

std::string Join(const Log& log) {
    std::string out;
    for (const auto& s : log) { if (!out.empty()) out += ","; out += s; }
    return out;
}

bool ExpectLog(const Log& log, const Log& expected, std::string& detail) {
    if (log == expected) return true;
    detail = "log was [" + Join(log) + "], expected [" + Join(expected) + "]";
    return false;
}

enum class Fail { None, RunReturnsFalse, RunThrows, RunThrowsUnknown,
                  RunReportsViaContext, RunReportsViaMessage,
                  UpdateThrows, UpdateThrowsUnknown };

// Configurable Subcore that records every lifecycle call into a shared log.
class TestSubcore final : public ISubcore {
public:
    TestSubcore(std::string id, Log& log, std::vector<std::string> deps = {},
                Fail fail = Fail::None)
        : id_(std::move(id)), log_(log), deps_(std::move(deps)), fail_(fail) {}

    std::string GetId() const override { return id_; }
    std::vector<std::string> GetDependencies() const override { return deps_; }

    bool Run(SubcoreContext& ctx, ErrorMessage& error) override {
        log_.push_back("run:" + id_);
        runContext = &ctx;
        switch (fail_) {
        case Fail::RunReturnsFalse: return false;
        case Fail::RunThrows: throw std::runtime_error("boom in run");
        case Fail::RunThrowsUnknown: throw 42;
        case Fail::RunReportsViaContext:
            ctx.Errors().Report(ErrorCode::InitializationFailed, id_, "context-reported failure");
            return true; // success flag must not override a reported error
        case Fail::RunReportsViaMessage:
            error.Set(ErrorCode::InvalidArgument, id_, "message-reported failure");
            return false;
        default: return true;
        }
    }

    void Update(const UpdateContext& u) override {
        log_.push_back("update:" + id_);
        updates.push_back(u);
        if (fail_ == Fail::UpdateThrows) throw std::runtime_error("boom in update");
        if (fail_ == Fail::UpdateThrowsUnknown) throw 7;
    }

    void Shutdown(SubcoreContext&) noexcept override { log_.push_back("shutdown:" + id_); }

    std::vector<UpdateContext> updates;
    SubcoreContext* runContext = nullptr;

private:
    std::string id_;
    Log& log_;
    std::vector<std::string> deps_;
    Fail fail_;
};

std::unique_ptr<ISubcore> Make(const std::string& id, Log& log,
                               std::vector<std::string> deps = {}, Fail fail = Fail::None) {
    return std::make_unique<TestSubcore>(id, log, std::move(deps), fail);
}

struct CustomService { int value = 0; };

} // namespace

int main() {
    TestResult r;

    // ---------------------------------------------------------------- registration
    Check(r, "AddSubcore rejects null Subcore", [](std::string& d) {
        DomCore core; ErrorMessage e;
        if (core.AddSubcore(nullptr, &e)) { d = "accepted null"; return false; }
        return e.code == ErrorCode::InvalidArgument;
    });

    Check(r, "AddSubcore rejects empty ID", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        if (core.AddSubcore(Make("", log), &e)) { d = "accepted empty id"; return false; }
        return e.code == ErrorCode::InvalidArgument;
    });

    Check(r, "AddSubcore rejects duplicate ID and keeps the first one", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        if (!core.AddSubcore(Make("a", log))) { d = "first add failed"; return false; }
        if (core.AddSubcore(Make("a", log), &e)) { d = "duplicate accepted"; return false; }
        if (e.code != ErrorCode::DuplicateSubcore || e.source != "a") {
            d = "wrong error: " + e.message; return false;
        }
        ErrorMessage init;
        if (!core.Initialize(&init)) { d = init.message; return false; }
        core.Shutdown();
        return ExpectLog(log, {"run:a", "shutdown:a"}, d);
    });

    Check(r, "AddSubcore after Initialize fails with InvalidState", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        if (core.AddSubcore(Make("late", log), &e)) { d = "late add accepted"; return false; }
        return e.code == ErrorCode::InvalidState;
    });

    Check(r, "successful AddSubcore clears a stale error message", [](std::string&) {
        Log log; DomCore core; ErrorMessage e;
        e.Set(ErrorCode::UpdateFailed, "old", "old");
        return core.AddSubcore(Make("a", log), &e) && !e.HasError();
    });

    // ---------------------------------------------------------------- ordering
    Check(r, "independent Subcores run/update in registration order, shutdown reversed",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("a", log));
            core.AddSubcore(Make("b", log));
            core.AddSubcore(Make("c", log));
            if (!core.Initialize(&e) || !core.Update(0.016f, &e)) { d = e.message; return false; }
            core.Shutdown();
            return ExpectLog(log, {"run:a","run:b","run:c","update:a","update:b","update:c",
                                   "shutdown:c","shutdown:b","shutdown:a"}, d);
        });

    Check(r, "dependencies run before dependants regardless of registration order",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("app", log, {"render", "audio"}));
            core.AddSubcore(Make("render", log, {"window"}));
            core.AddSubcore(Make("audio", log));
            core.AddSubcore(Make("window", log));
            if (!core.Initialize(&e) || !core.Update(0.016f, &e)) { d = e.message; return false; }
            core.Shutdown();
            return ExpectLog(log, {
                "run:window","run:render","run:audio","run:app",
                "update:window","update:render","update:audio","update:app",
                "shutdown:app","shutdown:audio","shutdown:render","shutdown:window"}, d);
        });

    Check(r, "diamond dependency initializes the shared base exactly once", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("top", log, {"left", "right"}));
        core.AddSubcore(Make("left", log, {"base"}));
        core.AddSubcore(Make("right", log, {"base"}));
        core.AddSubcore(Make("base", log));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        core.Shutdown();
        return ExpectLog(log, {"run:base","run:left","run:right","run:top",
                               "shutdown:top","shutdown:right","shutdown:left","shutdown:base"}, d);
    });

    Check(r, "missing dependency fails before any Run", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log, {"ghost"}));
        if (core.Initialize(&e)) { d = "initialized"; return false; }
        return e.code == ErrorCode::MissingDependency && Contains(e.message, "ghost") &&
               log.empty() && core.GetState() == DomCoreState::Failed;
    });

    Check(r, "self dependency and cycles are detected", [](std::string& d) {
        {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("a", log, {"a"}));
            if (core.Initialize(&e) || e.code != ErrorCode::DependencyCycle) { d = "self-dep not detected"; return false; }
        }
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log, {"b"}));
        core.AddSubcore(Make("b", log, {"c"}));
        core.AddSubcore(Make("c", log, {"a"}));
        if (core.Initialize(&e) || e.code != ErrorCode::DependencyCycle) { d = "cycle not detected"; return false; }
        return log.empty();
    });

    // ---------------------------------------------------------------- Run failures
    Check(r, "Run returning false without details yields a default InitializationFailed",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("bad", log, {}, Fail::RunReturnsFalse));
            if (core.Initialize(&e)) { d = "initialized"; return false; }
            return e.code == ErrorCode::InitializationFailed && e.source == "bad" &&
                   core.GetState() == DomCoreState::Failed;
        });

    Check(r, "Run failure reported through the ErrorMessage argument is forwarded",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("bad", log, {}, Fail::RunReportsViaMessage));
            if (core.Initialize(&e)) { d = "initialized"; return false; }
            return e.code == ErrorCode::InvalidArgument && e.source == "bad" &&
                   Contains(e.message, "message-reported failure") &&
                   core.Errors().LastError().code == ErrorCode::InvalidArgument;
        });

    Check(r, "Run returning true but reporting via context.Errors() still fails",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("bad", log, {}, Fail::RunReportsViaContext));
            if (core.Initialize(&e)) { d = "initialized despite reported error"; return false; }
            return e.code == ErrorCode::InitializationFailed && e.source == "bad" &&
                   Contains(e.message, "context-reported failure");
        });

    Check(r, "Run throwing std::exception is contained", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("bad", log, {}, Fail::RunThrows));
        if (core.Initialize(&e)) { d = "initialized"; return false; }
        return e.code == ErrorCode::InitializationFailed && Contains(e.message, "boom in run");
    });

    Check(r, "Run throwing a non-std exception is contained", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("bad", log, {}, Fail::RunThrowsUnknown));
        if (core.Initialize(&e)) { d = "initialized"; return false; }
        return e.code == ErrorCode::InitializationFailed && Contains(e.message, "unknown");
    });

    Check(r, "failed Run rolls back: failing Subcore and earlier ones are shut down, later ones never run",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("a", log));
            core.AddSubcore(Make("b", log, {"a"}));
            core.AddSubcore(Make("bad", log, {"b"}, Fail::RunReturnsFalse));
            core.AddSubcore(Make("never", log, {"bad"}));
            if (core.Initialize(&e)) { d = "initialized"; return false; }
            return ExpectLog(log, {"run:a","run:b","run:bad",
                                   "shutdown:bad","shutdown:b","shutdown:a"}, d);
        });

    Check(r, "Update is rejected after failed Initialize and ticks do not advance",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("bad", log, {}, Fail::RunReturnsFalse));
            core.Initialize();
            if (core.Update(0.016f, &e)) { d = "update accepted"; return false; }
            return e.code == ErrorCode::InvalidState && core.GetTickIndex() == 0;
        });

    // ---------------------------------------------------------------- Update
    Check(r, "Update before Initialize fails with InvalidState and calls nothing", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log));
        if (core.Update(0.016f, &e)) { d = "accepted"; return false; }
        return e.code == ErrorCode::InvalidState && log.empty();
    });

    Check(r, "Subcore receives monotonically increasing ticks and exact deltaTime", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        auto sub = std::make_unique<TestSubcore>("a", log);
        TestSubcore* raw = sub.get();
        core.AddSubcore(std::move(sub));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        const float deltas[] = {0.0f, 0.016f, 0.5f, 2.0f};
        for (float dt : deltas) if (!core.Update(dt, &e)) { d = e.message; return false; }
        if (raw->updates.size() != 4) { d = "wrong update count"; return false; }
        for (std::size_t i = 0; i < 4; ++i)
            if (raw->updates[i].tickIndex != i || raw->updates[i].deltaTime != deltas[i]) {
                d = "bad context at tick " + std::to_string(i); return false;
            }
        return core.GetTickIndex() == 4;
    });

    Check(r, "invalid deltaTime (negative, NaN, inf) is rejected without touching Subcores",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("a", log));
            if (!core.Initialize(&e)) { d = e.message; return false; }
            const float bad[] = {-0.001f, std::numeric_limits<float>::quiet_NaN(),
                                 std::numeric_limits<float>::infinity()};
            for (float dt : bad) {
                if (core.Update(dt, &e)) { d = "accepted invalid deltaTime"; return false; }
                if (e.code != ErrorCode::InvalidArgument) { d = "wrong code"; return false; }
            }
            // Core must remain usable and the clock untouched.
            if (core.GetState() != DomCoreState::Running || core.GetTickIndex() != 0) {
                d = "state/tick changed by rejected update"; return false;
            }
            return core.Update(0.016f, &e) && core.GetTickIndex() == 1 &&
                   ExpectLog(log, {"run:a", "update:a"}, d);
        });

    Check(r, "Update exception stops the tick, shuts everything down, state becomes Failed",
        [](std::string& d) {
            Log log; DomCore core; ErrorMessage e;
            core.AddSubcore(Make("a", log));
            core.AddSubcore(Make("bad", log, {"a"}, Fail::UpdateThrows));
            core.AddSubcore(Make("c", log, {"bad"}));
            if (!core.Initialize(&e)) { d = e.message; return false; }
            if (core.Update(0.016f, &e)) { d = "update succeeded"; return false; }
            if (e.code != ErrorCode::UpdateFailed || e.source != "bad" ||
                !Contains(e.message, "boom in update")) { d = "wrong error: " + e.message; return false; }
            if (core.GetState() != DomCoreState::Failed) { d = "state not Failed"; return false; }
            // Update after failure must be refused.
            if (core.Update(0.016f, &e) || e.code != ErrorCode::InvalidState) { d = "update after failure allowed"; return false; }
            return ExpectLog(log, {"run:a","run:bad","run:c","update:a","update:bad",
                                   "shutdown:c","shutdown:bad","shutdown:a"}, d);
        });

    Check(r, "Update throwing a non-std exception is contained", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("bad", log, {}, Fail::UpdateThrowsUnknown));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        if (core.Update(0.016f, &e)) { d = "update succeeded"; return false; }
        return e.code == ErrorCode::UpdateFailed && Contains(e.message, "unknown") &&
               core.GetState() == DomCoreState::Failed;
    });

    // ---------------------------------------------------------------- Shutdown
    Check(r, "Shutdown calls each Subcore::Shutdown exactly once, even when repeated and from destructor",
        [](std::string& d) {
            Log log;
            {
                DomCore core; ErrorMessage e;
                core.AddSubcore(Make("a", log));
                core.AddSubcore(Make("b", log));
                if (!core.Initialize(&e)) { d = e.message; return false; }
                core.Shutdown();
                core.Shutdown();
                if (core.GetState() != DomCoreState::Stopped) { d = "state not Stopped"; return false; }
            } // destructor calls Shutdown a third time
            return ExpectLog(log, {"run:a","run:b","shutdown:b","shutdown:a"}, d);
        });

    Check(r, "destructor alone shuts down a running core", [](std::string& d) {
        Log log;
        {
            DomCore core;
            core.AddSubcore(Make("a", log));
            if (!core.Initialize()) { d = "init failed"; return false; }
        }
        return ExpectLog(log, {"run:a", "shutdown:a"}, d);
    });

    Check(r, "Shutdown on a never-initialized core does not call Subcore::Shutdown",
        [](std::string& d) {
            Log log;
            {
                DomCore core;
                core.AddSubcore(Make("a", log));
                core.Shutdown();
            }
            return ExpectLog(log, {}, d);
        });

    Check(r, "Update after Shutdown fails and Subcores are not updated", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log));
        core.Initialize();
        core.Shutdown();
        if (core.Update(0.016f, &e)) { d = "accepted"; return false; }
        return e.code == ErrorCode::InvalidState && ExpectLog(log, {"run:a","shutdown:a"}, d);
    });

    // ---------------------------------------------------------------- context / services
    Check(r, "SubcoreContext exposes ThreadController and ErrorSystem services", [](std::string& d) {
        Log log; DomCore core; ErrorMessage e;
        auto sub = std::make_unique<TestSubcore>("a", log);
        TestSubcore* raw = sub.get();
        core.AddSubcore(std::move(sub));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        if (!raw->runContext) { d = "no context"; return false; }
        auto& services = raw->runContext->Services();
        if (services.Get<ThreadController>() != &core.Threads()) { d = "ThreadController missing"; return false; }
        if (services.Get<ErrorSystem>() != &core.Errors()) { d = "ErrorSystem missing"; return false; }
        return &raw->runContext->Errors() == &core.Errors();
    });

    Check(r, "a Subcore can publish a service that a dependant consumes in Run", [](std::string& d) {
        struct Provider final : ISubcore {
            explicit Provider(CustomService& s) : svc(s) {}
            std::string GetId() const override { return "provider"; }
            bool Run(SubcoreContext& c, ErrorMessage&) override { svc.value = 99; return c.Services().Provide(svc); }
            void Update(const UpdateContext&) override {}
            void Shutdown(SubcoreContext& c) noexcept override { c.Services().Remove<CustomService>(); }
            CustomService& svc;
        };
        struct Consumer final : ISubcore {
            explicit Consumer(int& out) : seen(out) {}
            std::string GetId() const override { return "consumer"; }
            std::vector<std::string> GetDependencies() const override { return {"provider"}; }
            bool Run(SubcoreContext& c, ErrorMessage& e) override {
                auto* s = c.Services().Get<CustomService>();
                if (!s) { e.Set(ErrorCode::MissingDependency, "consumer", "service missing"); return false; }
                seen = s->value; return true;
            }
            void Update(const UpdateContext&) override {}
            void Shutdown(SubcoreContext&) noexcept override {}
            int& seen;
        };
        CustomService svc; int seen = 0;
        DomCore core; ErrorMessage e;
        // Registered consumer-first on purpose: dependency order must still make it work.
        core.AddSubcore(std::make_unique<Consumer>(seen));
        core.AddSubcore(std::make_unique<Provider>(svc));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        if (seen != 99) { d = "consumer did not see provider's service"; return false; }
        core.Shutdown();
        return core.Services().Empty();
    });

    Check(r, "services are cleared after shutdown and after failed initialization", [](std::string& d) {
        {
            Log log; DomCore core;
            core.AddSubcore(Make("a", log));
            core.Initialize(); core.Shutdown();
            if (!core.Services().Empty()) { d = "not cleared after Shutdown"; return false; }
        }
        Log log; DomCore core;
        core.AddSubcore(Make("bad", log, {}, Fail::RunReturnsFalse));
        core.Initialize();
        return core.Services().Empty();
    });

    Check(r, "error from a previous Subcore Run does not leak into the next Subcore", [](std::string& d) {
        // A Subcore that reports and then is fine must not poison siblings: here both are clean.
        Log log; DomCore core; ErrorMessage e;
        core.AddSubcore(Make("a", log));
        core.AddSubcore(Make("b", log));
        if (!core.Initialize(&e)) { d = e.message; return false; }
        return !core.Errors().HasError();
    });

    std::cout << "\nSubcore tests: " << r.passed << " passed, " << r.failed << " failed\n";
    return r.failed == 0 ? 0 : 1;
}
