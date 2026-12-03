#pragma once

#include "resource/resource.h"
#include "render/texture.h"

#include <string>
#include <vector>

class TextureResource : public Resource {
private:
    Texture2D texture;

public:
    TextureResource(
        const std::string& id,
        const std::string& path
    );

    bool Load();

    bool LoadAtlas(
        const std::vector<std::string>& paths
    );

    Texture2D& GetTexture();
    const Texture2D& GetTexture() const;
};