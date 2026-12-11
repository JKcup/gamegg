#include "resource/texture_resource.h"

TextureResource::TextureResource(
    const std::string& id,
    const std::string& path
)
    : Resource(id, path)
{
}

bool TextureResource::Load() {
    if (!texture.Load(GetPath())) {
        SetLoaded(false);
        return false;
    }

    SetLoaded(true);
    return true;
}

bool TextureResource::LoadAtlas(
    const std::vector<std::string>& paths
) {
    if (!texture.LoadAtlas(paths)) {
        SetLoaded(false);
        return false;
    }

    SetLoaded(true);
    return true;
}

Texture2D& TextureResource::GetTexture() {
    return texture;
}

const Texture2D& TextureResource::GetTexture() const {
    return texture;
}