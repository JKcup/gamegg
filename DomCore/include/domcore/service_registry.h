#pragma once

#include <typeindex>
#include <unordered_map>

namespace gamegg::core {

// Non-owning registry. The caller retains ownership of every registered service.
class ServiceRegistry {
public:
    ServiceRegistry() = default;
    ServiceRegistry(const ServiceRegistry&) = delete;
    ServiceRegistry& operator=(const ServiceRegistry&) = delete;

    template <typename T>
    bool Provide(T& service) {
        const auto key = std::type_index(typeid(T));
        const auto result = services_.emplace(key, static_cast<void*>(&service));
        return result.second;
    }

    template <typename T>
    T* Get() noexcept {
        const auto it = services_.find(std::type_index(typeid(T)));
        if (it == services_.end()) {
            return nullptr;
        }

        return static_cast<T*>(it->second);
    }

    template <typename T>
    const T* Get() const noexcept {
        const auto it = services_.find(std::type_index(typeid(T)));
        if (it == services_.end()) {
            return nullptr;
        }

        return static_cast<const T*>(it->second);
    }

    template <typename T>
    bool Remove() noexcept {
        return services_.erase(std::type_index(typeid(T))) != 0;
    }

    void Clear() noexcept {
        services_.clear();
    }

    bool Empty() const noexcept {
        return services_.empty();
    }

private:
    std::unordered_map<std::type_index, void*> services_;
};

} // namespace gamegg::core
