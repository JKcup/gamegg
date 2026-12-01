#define STB_IMAGE_IMPLEMENTATION
#include "vendor/stb_image.h"

#include "render/texture.h"

#include <algorithm>
#include <iostream>
#include <vector>

Texture2D::~Texture2D() {
    Destroy();
}

bool Texture2D::Load(const std::string& path) {
    Destroy();

    int width = 0;
    int height = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* pixels = stbi_load(
        path.c_str(),
        &width,
        &height,
        nullptr,
        STBI_rgb_alpha
    );

    if (!pixels) {
        std::cerr << "Failed to load texture: "
                  << path << '\n';
        return false;
    }

    glGenTextures(1, &ID);
    glBindTexture(GL_TEXTURE_2D, ID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels
    );

    stbi_image_free(pixels);

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Texture loaded: "
              << width << "x" << height << '\n';

    return true;
}


bool Texture2D::LoadAtlas(
    const std::string& basePath,
    const std::string& stonePath
) {
    Destroy();

    constexpr int ATLAS_SOURCE_WIDTH = 384;
    constexpr int ATLAS_HEIGHT = 64;
    constexpr int ATLAS_WIDTH = ATLAS_SOURCE_WIDTH * 2;

    stbi_set_flip_vertically_on_load(true);

    int baseWidth = 0;
    int baseHeight = 0;

    unsigned char* basePixels = stbi_load(
        basePath.c_str(),
        &baseWidth,
        &baseHeight,
        nullptr,
        STBI_rgb_alpha
    );

    if (!basePixels) {
        std::cerr << "Failed to load base atlas: "
                  << basePath << '\n';
        return false;
    }

    if (baseWidth != ATLAS_SOURCE_WIDTH ||
        baseHeight != ATLAS_HEIGHT) {
        std::cerr << "Invalid base atlas size. Expected 384x64, got "
                  << baseWidth << "x" << baseHeight << '\n';

        stbi_image_free(basePixels);
        return false;
    }

    int stoneWidth = 0;
    int stoneHeight = 0;

    unsigned char* stonePixels = stbi_load(
        stonePath.c_str(),
        &stoneWidth,
        &stoneHeight,
        nullptr,
        STBI_rgb_alpha
    );

    if (!stonePixels) {
        std::cerr << "Failed to load stone atlas: "
                  << stonePath << '\n';

        stbi_image_free(basePixels);
        return false;
    }

    if (stoneWidth != ATLAS_SOURCE_WIDTH ||
        stoneHeight != ATLAS_HEIGHT) {
        std::cerr << "Invalid stone atlas size. Expected 384x64, got "
                  << stoneWidth << "x" << stoneHeight << '\n';

        stbi_image_free(basePixels);
        stbi_image_free(stonePixels);
        return false;
    }

    std::vector<unsigned char> atlasPixels(
        ATLAS_WIDTH * ATLAS_HEIGHT * 4
    );

    // Первый атлас: тайлы 0–5.
    // Первый атлас: тайлы 0–5.
for (int y = 0; y < ATLAS_HEIGHT; ++y) {
    const int sourceIndex =
        y * ATLAS_SOURCE_WIDTH * 4;

    const int targetIndex =
        y * ATLAS_WIDTH * 4;

    std::copy_n(
        basePixels + sourceIndex,
        ATLAS_SOURCE_WIDTH * 4,
        atlasPixels.data() + targetIndex
    );
}

    // Второй атлас: тайлы 6–11.
    for (int y = 0; y < ATLAS_HEIGHT; ++y) {
        for (int x = 0; x < ATLAS_SOURCE_WIDTH; ++x) {
            const int sourceIndex =
                (y * ATLAS_SOURCE_WIDTH + x) * 4;

            const int targetIndex =
                (y * ATLAS_WIDTH + ATLAS_SOURCE_WIDTH + x) * 4;

            for (int channel = 0; channel < 4; ++channel) {
                atlasPixels[targetIndex + channel] =
                    stonePixels[sourceIndex + channel];
            }
        }
    }

    stbi_image_free(basePixels);
    stbi_image_free(stonePixels);

    glGenTextures(1, &ID);
    glBindTexture(GL_TEXTURE_2D, ID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        ATLAS_WIDTH,
        ATLAS_HEIGHT,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        atlasPixels.data()
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Texture atlas created: "
              << ATLAS_WIDTH << "x" << ATLAS_HEIGHT << '\n';

    return true;
}


void Texture2D::Bind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, ID);
}

void Texture2D::Destroy() {
    if (ID != 0) {
        glDeleteTextures(1, &ID);
        ID = 0;
    }
}