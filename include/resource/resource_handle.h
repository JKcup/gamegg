
#pragma once

#include <memory>
#include <type_traits>

template<typename T>
class ResourceHandle {
private:
    static_assert(
        std::is_base_of_v<class Resource, T>,
        "T must inherit from Resource"
    );

    std::shared_ptr<T> resource;

public:
    ResourceHandle() = default;

    explicit ResourceHandle(const std::shared_ptr<T>& resource)
        : resource(resource)
    {
    }

    T* Get() const {
        return resource.get();
    }

    T* operator->() const {
        return resource.get();
    }

    T& operator*() const {
        return *resource;
    }

    bool IsValid() const {
        return resource != nullptr;
    }

    explicit operator bool() const {
        return IsValid();
    }

    void Reset() {
        resource.reset();
    }

    long UseCount() const {
        return resource.use_count();
    }
};
