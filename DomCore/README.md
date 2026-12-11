# DomCore

**DomCore** is the minimal runtime foundation of the GamEgg engine. It owns the lifecycle of registered Subcores and provides shared infrastructure; it does not contain game systems such as rendering, input, physics, blocks, entities, or world management.

## Current scope

- Register Subcores by their own stable ID.
- Resolve declared Subcore dependencies and detect missing dependencies/cycles.
- Start Subcores with `Run`, update them with `Update`, and stop them with `Shutdown`.
- Roll back startup in reverse order if a Subcore cannot start.
- Give every Subcore the same `UpdateContext` for each DomCore tick.
- Provide a shared `Timer` (`deltaTime` + `tickIndex`) and a common `ErrorSystem`.
- Provide a typed non-owning `ServiceRegistry`.
- Provide a shared thread pool and controller-managed dedicated threads.
- Keep the foundation independent of SDL, OpenGL, and game-specific concepts.

## Build (C++17)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/domcore_example
```

## Subcore contract

```cpp
class MySubcore final : public gamegg::core::ISubcore {
public:
    std::string GetId() const override { return "my_subcore"; }

    bool Run(gamegg::core::SubcoreContext& context,
             gamegg::core::ErrorMessage& error) override {
        (void)context;
        (void)error;
        return true;
    }

    void Update(const gamegg::core::UpdateContext& update) override {
        (void)update;
    }

    void Shutdown(gamegg::core::SubcoreContext& context) noexcept override {
        (void)context;
    }
};
```

### Lifecycle

1. `DomCore::AddSubcore` asks the Subcore for its ID and registers it.
2. `DomCore::Initialize` resolves dependencies and calls `Run` in dependency order.
3. A Subcore that cannot start returns `false` and reports a structured `ErrorMessage`. It can report through the `error` argument or the shared `context.Errors()` endpoint.
4. If startup succeeds, DomCore calls `Update` once per shared tick. All Subcores receive the same `deltaTime` and `tickIndex` for that tick.
5. `Shutdown` is called in reverse initialization order. Dedicated Subcore threads are asked to stop and joined before Subcore resources are released.

A failed Subcore is not updated. If `Run` fails, DomCore reports `SubCore [id] don't work` when no more specific diagnostic was supplied, then rolls back startup.

## Shared time

The clock belongs to DomCore, not to individual Subcores. `Timer` advances once for each `DomCore::Update` call. Every active Subcore receives the same immutable `UpdateContext`; Subcores do not maintain independent engine tick counters.

## Error reporting

`ErrorMessage` is the common structured diagnostic (`code`, `source`, `message`). `ErrorSystem` is one shared reporting endpoint owned by DomCore and exposed through `SubcoreContext::Errors()`. It does not print or log; the caller decides how to display or persist errors.

## Services and threads

`ServiceRegistry` is non-owning: the publishing Subcore retains ownership of its service. `ThreadController` is available through `context.Services()` and `DomCore::Threads()`. Subcore-owned threads should observe `ThreadStopToken::StopRequested()` and exit cooperatively.

## Intentionally outside DomCore

Rendering, input, physics, world/block/entity systems, resource management, scripting, mod loading, and platform-specific integration belong in Subcores or higher-level APIs.
