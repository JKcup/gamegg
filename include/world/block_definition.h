#pragma once

#include <cstdint>
#include <string>

enum class RenderMode {
    None,
    Opaque,
    Cutout,
    Transparent
};

struct BlockProperties {
    bool solid = false;
    bool transparent = false;
    bool replaceable = false;
};

struct TextureReference {
    std::string file;
    int tile = 0;
    int atlasTile = 0;
};

struct BlockTextures {
    TextureReference nx;
    TextureReference px;
    TextureReference ny;
    TextureReference py;
    TextureReference nz;
    TextureReference pz;
};

struct BlockDefinition {
    uint8_t id = 0;
    std::string name;

    BlockProperties properties;
    RenderMode renderMode = RenderMode::None;

    BlockTextures textures;
};