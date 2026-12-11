# ThreadController

`ThreadController` is a DomCore-owned service for work that needs to run outside
the calling thread. It is intentionally generic: it does not know which Subcore
submitted a pool task or what that task does.

## Shared worker pool

Use `Submit()` for short or parallelizable jobs that can share a queue. It returns
a `std::future<T>` (or `std::future<void>`). Call `get()` to retrieve the result;
exceptions thrown by the callable are rethrown by `get()`.

```cpp
auto* threads = context.Services().Get<gamegg::core::ThreadController>();
if (!threads) {
    return false;
}

auto future = threads->Submit([] {
    return 20 + 22;
});
const int answer = future.get();
```

The default worker count is `min(hardware_concurrency() - 1, 8)`, with a minimum
of one. Configure it by constructing `DomCore` with an explicit worker count:

```cpp
gamegg::core::DomCore core(4);
```

## Dedicated Subcore threads

Use a dedicated thread for long-lived loops or tasks that need an independent
execution thread. Every dedicated thread must have an owner Subcore ID. The callback
receives a cooperative stop token:

```cpp
const auto handle = threads->CreateThread(
    GetId(),
    "background_worker",
    [](const gamegg::core::ThreadStopToken& stop) {
        while (!stop.StopRequested()) {
            // Do a bounded unit of work.
        }
    });
```

The token does not forcibly interrupt a thread. The callback must check it regularly
and return. A callback that ignores the stop request can prevent DomCore shutdown
from completing.

The Subcore can request an early stop with `RequestStop(handle)`, wait with
`JoinThread(handle)`, or use `StopAndJoin(handle)`. It can also operate on all its
threads using `RequestStopOwnedThreads(GetId())` and
`JoinOwnedThreads(GetId())`.

## Failure reporting

An exception from a pool task is stored in its future. An exception escaping a
dedicated-thread callback is captured and can be retrieved with
`GetThreadError(handle, error)`. Thread creation and joining failures use
`ErrorMessage` and `ErrorCode`.

## Shutdown contract

DomCore stops accepting work, requests cancellation of dedicated threads, drains
queued pool tasks, and joins the controller's threads before invoking Subcore
`Shutdown()` callbacks. This ensures that background work does not continue
using Subcore-owned resources after those resources are released. Consequently,
`Shutdown()` must not schedule new work. DomCore shutdown must be initiated from
the thread that owns the DomCore instance, not from one of its worker callbacks.
