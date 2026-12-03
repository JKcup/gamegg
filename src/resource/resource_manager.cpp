#include "resource/resource_manager.h"

void ResourceManager::Clear() {
    resources.clear();
}

std::size_t ResourceManager::GetResourceCount() const {
    return resources.size();
}