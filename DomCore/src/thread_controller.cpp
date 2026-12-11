#include "domcore/thread_controller.h"

#include <exception>
#include <stdexcept>

namespace gamegg::core {

ThreadController::~ThreadController() {
    Shutdown();
}

void ThreadController::SetError(ErrorMessage* destination, ErrorCode code,
                                const std::string& source,
                                const std::string& message) noexcept {
    if (destination == nullptr) return;
    try {
        destination->Set(code, source, message);
    } catch (...) {
        // Error reporting must not make a noexcept cleanup operation terminate.
    }
}

bool ThreadController::Start(std::size_t workerCount, ErrorMessage* error) {
    if (error != nullptr) error->Clear();

    std::unique_lock<std::mutex> lock(mutex_);
    if (started_ || stopping_) {
        SetError(error, ErrorCode::InvalidState, "ThreadController",
                 "ThreadController can only be started once.");
        return false;
    }

    if (workerCount == 0) {
        const unsigned int hardwareThreads = std::thread::hardware_concurrency();
        workerCount = hardwareThreads > 1
            ? static_cast<std::size_t>(hardwareThreads - 1)
            : 1;
        // Avoid unexpectedly creating hundreds of workers on high-core-count hosts.
        if (workerCount > 8) workerCount = 8;
    }

    try {
        workers_.reserve(workerCount);
        for (std::size_t i = 0; i < workerCount; ++i) {
            workers_.emplace_back([this]() { WorkerLoop(); });
        }
        started_ = true;
        return true;
    } catch (const std::exception& exception) {
        stopping_ = true;
        condition_.notify_all();
        lock.unlock();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) worker.join();
        }
        lock.lock();
        workers_.clear();
        stopping_ = false;
        SetError(error, ErrorCode::ThreadStartFailed, "ThreadController",
                 std::string("Failed to start worker threads: ") + exception.what());
        return false;
    } catch (...) {
        stopping_ = true;
        condition_.notify_all();
        lock.unlock();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) worker.join();
        }
        lock.lock();
        workers_.clear();
        stopping_ = false;
        SetError(error, ErrorCode::ThreadStartFailed, "ThreadController",
                 "Failed to start worker threads due to an unknown exception.");
        return false;
    }
}

void ThreadController::Enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_ || stopping_) {
            throw std::runtime_error("ThreadController is not accepting tasks.");
        }
        tasks_.push(std::move(task));
    }
    condition_.notify_one();
}

void ThreadController::WorkerLoop() noexcept {
    for (;;) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [this]() { return stopping_ || !tasks_.empty(); });
            if (stopping_ && tasks_.empty()) return;
            task = std::move(tasks_.front());
            tasks_.pop();
        }

        try {
            task();
        } catch (...) {
            // Submit() uses packaged_task, which captures task exceptions in its future.
            // This guard also protects the worker if an internal task violates that contract.
        }
    }
}

ThreadHandle ThreadController::CreateThread(std::string ownerId,
                                             std::string name,
                                             ThreadFunction function,
                                             ErrorMessage* error) {
    if (error != nullptr) error->Clear();
    if (ownerId.empty() || !function) {
        SetError(error, ErrorCode::InvalidArgument, "ThreadController",
                 "A dedicated thread requires a non-empty owner ID and a valid function.");
        return {};
    }

    auto record = std::make_shared<DedicatedThread>();
    record->ownerId = std::move(ownerId);
    record->name = std::move(name);
    record->stopState = std::make_shared<detail::ThreadStopState>();

    std::lock_guard<std::mutex> lock(mutex_);
    if (!started_ || stopping_) {
        SetError(error, ErrorCode::InvalidState, "ThreadController",
                 "Dedicated threads can only be created while the controller is running.");
        return {};
    }

    record->handle.id = nextThreadId_++;
    if (record->handle.id == 0) record->handle.id = nextThreadId_++;
    dedicatedThreads_.emplace(record->handle.id, record);

    try {
        const ThreadStopToken token(record->stopState);
        record->thread = std::thread([record, function = std::move(function), token]() mutable {
            try {
                function(token);
            } catch (const std::exception& exception) {
                try {
                    std::lock_guard<std::mutex> errorLock(record->errorMutex);
                    record->error.Set(ErrorCode::DedicatedThreadFailed,
                                      record->ownerId,
                                      std::string("Dedicated thread '") + record->name +
                                      "' failed: " + exception.what());
                } catch (...) {}
            } catch (...) {
                try {
                    std::lock_guard<std::mutex> errorLock(record->errorMutex);
                    record->error.Set(ErrorCode::DedicatedThreadFailed,
                                      record->ownerId,
                                      std::string("Dedicated thread '") + record->name +
                                      "' failed with an unknown exception.");
                } catch (...) {}
            }
            record->finished.store(true, std::memory_order_release);
        });
    } catch (const std::exception& exception) {
        dedicatedThreads_.erase(record->handle.id);
        SetError(error, ErrorCode::ThreadStartFailed, record->ownerId,
                 std::string("Failed to create dedicated thread: ") + exception.what());
        return {};
    } catch (...) {
        dedicatedThreads_.erase(record->handle.id);
        SetError(error, ErrorCode::ThreadStartFailed, record->ownerId,
                 "Failed to create dedicated thread due to an unknown exception.");
        return {};
    }

    return record->handle;
}

std::shared_ptr<ThreadController::DedicatedThread>
ThreadController::FindThread(ThreadHandle handle) const noexcept {
    if (!handle) return {};
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = dedicatedThreads_.find(handle.id);
    return it == dedicatedThreads_.end() ? nullptr : it->second;
}

bool ThreadController::RequestStop(ThreadHandle handle, ErrorMessage* error) noexcept {
    if (error != nullptr) error->Clear();
    const auto record = FindThread(handle);
    if (!record) {
        SetError(error, ErrorCode::InvalidArgument, "ThreadController",
                 "Unknown dedicated thread handle.");
        return false;
    }
    record->stopState->requested.store(true, std::memory_order_release);
    return true;
}

bool ThreadController::JoinThread(ThreadHandle handle, ErrorMessage* error) noexcept {
    if (error != nullptr) error->Clear();
    const auto record = FindThread(handle);
    if (!record) {
        SetError(error, ErrorCode::InvalidArgument, "ThreadController",
                 "Unknown dedicated thread handle.");
        return false;
    }

    std::lock_guard<std::mutex> joinLock(record->joinMutex);
    if (!record->thread.joinable()) return true;
    if (record->thread.get_id() == std::this_thread::get_id()) {
        SetError(error, ErrorCode::InvalidState, record->ownerId,
                 "A dedicated thread cannot join itself.");
        return false;
    }

    try {
        record->thread.join();
        return true;
    } catch (const std::exception& exception) {
        SetError(error, ErrorCode::ThreadJoinFailed, record->ownerId,
                 std::string("Failed to join dedicated thread: ") + exception.what());
    } catch (...) {
        SetError(error, ErrorCode::ThreadJoinFailed, record->ownerId,
                 "Failed to join dedicated thread due to an unknown exception.");
    }
    return false;
}

bool ThreadController::StopAndJoin(ThreadHandle handle, ErrorMessage* error) noexcept {
    if (!RequestStop(handle, error)) return false;
    return JoinThread(handle, error);
}

void ThreadController::RequestStopOwnedThreads(const std::string& ownerId) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& entry : dedicatedThreads_) {
        if (entry.second->ownerId == ownerId) {
            entry.second->stopState->requested.store(true, std::memory_order_release);
        }
    }
}

void ThreadController::JoinOwnedThreads(const std::string& ownerId) {
    std::vector<std::shared_ptr<DedicatedThread>> owned;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& entry : dedicatedThreads_) {
            if (entry.second->ownerId == ownerId) owned.push_back(entry.second);
        }
    }

    for (const auto& record : owned) {
        std::lock_guard<std::mutex> joinLock(record->joinMutex);
        if (record->thread.joinable() &&
            record->thread.get_id() != std::this_thread::get_id()) {
            try { record->thread.join(); } catch (...) {}
        }
    }
}

bool ThreadController::GetThreadError(ThreadHandle handle, ErrorMessage& error) const {
    const auto record = FindThread(handle);
    if (!record) return false;
    std::lock_guard<std::mutex> lock(record->errorMutex);
    error = record->error;
    return error.HasError();
}

std::size_t ThreadController::GetWorkerCount() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return workers_.size();
}

std::size_t ThreadController::GetDedicatedThreadCount() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return dedicatedThreads_.size();
}

bool ThreadController::IsRunning() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return started_ && !stopping_;
}

void ThreadController::Shutdown() noexcept {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_ && workers_.empty() && dedicatedThreads_.empty()) return;
        stopping_ = true;
        for (const auto& entry : dedicatedThreads_) {
            entry.second->stopState->requested.store(true, std::memory_order_release);
        }
    }

    condition_.notify_all();

    // Once stopping_ is set, CreateThread cannot mutate the map, so it is safe
    // to walk the records without holding mutex_ while joining them.
    for (const auto& entry : dedicatedThreads_) {
        const auto& record = entry.second;
        std::lock_guard<std::mutex> joinLock(record->joinMutex);
        if (record->thread.joinable() &&
            record->thread.get_id() != std::this_thread::get_id()) {
            try { record->thread.join(); } catch (...) {}
        }
    }

    for (std::thread& worker : workers_) {
        if (worker.joinable() && worker.get_id() != std::this_thread::get_id()) {
            try { worker.join(); } catch (...) {}
        }
    }

    std::lock_guard<std::mutex> lock(mutex_);
    workers_.clear();
    dedicatedThreads_.clear();
    while (!tasks_.empty()) tasks_.pop();
    started_ = false;
    // stopping_ remains true: this controller is intentionally one-shot.
}

} // namespace gamegg::core
