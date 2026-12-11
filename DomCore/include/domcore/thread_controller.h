#pragma once

#include "domcore/error_message.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace gamegg::core {

namespace detail {
struct ThreadStopState { std::atomic<bool> requested{false}; };
}

class ThreadStopToken {
public:
    ThreadStopToken() = default;
    explicit ThreadStopToken(std::shared_ptr<detail::ThreadStopState> state)
        : state_(std::move(state)) {}
    bool StopRequested() const noexcept {
        return state_ && state_->requested.load(std::memory_order_acquire);
    }
private:
    std::shared_ptr<detail::ThreadStopState> state_;
};

struct ThreadHandle {
    std::uint64_t id = 0;
    explicit operator bool() const noexcept { return id != 0; }
};

class ThreadController {
public:
    using ThreadFunction = std::function<void(const ThreadStopToken&)>;
    ThreadController() = default;
    ~ThreadController();
    ThreadController(const ThreadController&) = delete;
    ThreadController& operator=(const ThreadController&) = delete;

    bool Start(std::size_t workerCount = 0, ErrorMessage* error = nullptr);

    template <typename Function, typename... Args>
    auto Submit(Function&& function, Args&&... args)
        -> std::future<typename std::invoke_result<Function, Args...>::type> {
        using Result = typename std::invoke_result<Function, Args...>::type;
        auto task = std::make_shared<std::packaged_task<Result()>>(
            std::bind(std::forward<Function>(function), std::forward<Args>(args)...));
        std::future<Result> result = task->get_future();
        Enqueue([task]() { (*task)(); });
        return result;
    }

    ThreadHandle CreateThread(std::string ownerId, std::string name,
                              ThreadFunction function, ErrorMessage* error = nullptr);
    bool RequestStop(ThreadHandle handle, ErrorMessage* error = nullptr) noexcept;
    bool JoinThread(ThreadHandle handle, ErrorMessage* error = nullptr) noexcept;
    bool StopAndJoin(ThreadHandle handle, ErrorMessage* error = nullptr) noexcept;
    void RequestStopOwnedThreads(const std::string& ownerId) noexcept;
    void JoinOwnedThreads(const std::string& ownerId);
    bool GetThreadError(ThreadHandle handle, ErrorMessage& error) const;
    std::size_t GetWorkerCount() const noexcept;
    std::size_t GetDedicatedThreadCount() const noexcept;
    bool IsRunning() const noexcept;
    void Shutdown() noexcept;

private:
    struct DedicatedThread {
        ThreadHandle handle;
        std::string ownerId;
        std::string name;
        std::thread thread;
        std::shared_ptr<detail::ThreadStopState> stopState;
        std::atomic<bool> finished{false};
        mutable std::mutex errorMutex;
        std::mutex joinMutex;
        ErrorMessage error;
    };

    void Enqueue(std::function<void()> task);
    void WorkerLoop() noexcept;
    std::shared_ptr<DedicatedThread> FindThread(ThreadHandle handle) const noexcept;
    static void SetError(ErrorMessage* destination, ErrorCode code,
                         const std::string& source, const std::string& message) noexcept;

    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::queue<std::function<void()>> tasks_;
    std::vector<std::thread> workers_;
    std::unordered_map<std::uint64_t, std::shared_ptr<DedicatedThread>> dedicatedThreads_;
    std::uint64_t nextThreadId_ = 1;
    bool started_ = false;
    bool stopping_ = false;
};

} // namespace gamegg::core
