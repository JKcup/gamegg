
#pragma once

#include "resource.h"
#include "resource_handle.h"
#include "resource_loader.h"

#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <utility>

class ResourceManager {
private:
    struct ResourceKey {
        std::string id;
        std::type_index type{typeid(void)};

        bool operator==(const ResourceKey& other) const {
            return id == other.id && type == other.type;
        }
    };

    struct ResourceKeyHash {
        std::size_t operator()(const ResourceKey& key) const {
            const std::size_t idHash =
                std::hash<std::string>{}(key.id);

            const std::size_t typeHash =
                key.type.hash_code();

            return idHash ^ (typeHash << 1);
        }
    };

    std::unordered_map<
        ResourceKey,
        std::shared_ptr<Resource>,
        ResourceKeyHash
    > resources;

    std::unordered_map<
        std::type_index,
        std::shared_ptr<void>
    > loaders;

public:
    template<typename T>
    void RegisterLoader(
        std::shared_ptr<ResourceLoader<T>> loader
    ) {
        loaders[typeid(T)] = std::move(loader);
    }

    template<typename T>
    ResourceHandle<T> Load(
        const std::string& id,
        const std::string& path
    ) {
        ResourceKey key{id, typeid(T)};

        auto existing = resources.find(key);

        if (existing != resources.end()) {
            return ResourceHandle<T>(
                std::static_pointer_cast<T>(existing->second)
            );
        }

        auto loaderIt = loaders.find(typeid(T));

        if (loaderIt == loaders.end()) {
            return {};
        }

        auto loader = std::static_pointer_cast<
            ResourceLoader<T>
        >(loaderIt->second);

        std::shared_ptr<T> resource = loader->Load(id, path);

        if (!resource) {
            return {};
        }

        resources.emplace(key, resource);

        return ResourceHandle<T>(resource);
    }

    template<typename T>
    void Unload(const std::string& id) {
        resources.erase(ResourceKey{id, typeid(T)});
    }

    void Clear();

    std::size_t GetResourceCount() const;
    template<typename T, typename Factory>
        ResourceHandle<T> LoadWith(
            const std::string& id,
            Factory&& factory
        ) {
            ResourceKey key{id, typeid(T)};

            auto existing = resources.find(key);

            if (existing != resources.end()) {
                return ResourceHandle<T>(
                    std::static_pointer_cast<T>(existing->second)
                );
            }

            std::shared_ptr<T> resource =
                std::forward<Factory>(factory)();

            if (!resource) {
                return {};
            }

            resources.emplace(key, resource);

            return ResourceHandle<T>(resource);
        }
};
