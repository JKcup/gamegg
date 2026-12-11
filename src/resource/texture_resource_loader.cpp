#include "resource/texture_resource_loader.h"

std::shared_ptr<TextureResource> TextureResourceLoader::Load(
    const std::string& id,
    const std::string& path
) {
    auto resource = std::make_shared<TextureResource>(
        id,
        path
    );

    if (!resource->Load()) {
        return nullptr;
    }

    return resource;
}

std::shared_ptr<TextureResource> TextureResourceLoader::LoadAtlas(
    const std::string& id,
    const std::vector<std::string>& paths
) {
    auto resource = std::make_shared<TextureResource>(
        id,
        ""
    );

    if (!resource->LoadAtlas(paths)) {
        return nullptr;
    }

    return resource;
}