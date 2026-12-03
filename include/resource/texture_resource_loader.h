#pragma once

#include "resource/resource_loader.h"
#include "resource/texture_resource.h"

#include <memory>
#include <string>
#include <vector>

class TextureResourceLoader
    : public ResourceLoader<TextureResource> {

public:
    std::shared_ptr<TextureResource> Load(
        const std::string& id,
        const std::string& path
    ) override;

    std::shared_ptr<TextureResource> LoadAtlas(
        const std::string& id,
        const std::vector<std::string>& paths
    );
};