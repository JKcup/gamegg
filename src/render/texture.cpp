
#define STB_IMAGE_IMPLEMENTATION
#include "vendor/stb_image.h"

#include "render/texture.h"

#include <algorithm>
#include <iostream>
#include <vector>

namespace {
    constexpr int SOURCE_WIDTH = 384;
    constexpr int ATLAS_HEIGHT = 64;
    constexpr int CHANNELS = 4;
}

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
    const std::vector<std::string>& paths
) {
    Destroy();

    if (paths.empty()) {
        std::cerr << "Cannot create empty texture atlas\n";
        return false;
    }

    const int atlasWidth =
        SOURCE_WIDTH * static_cast<int>(paths.size());

    std::vector<unsigned char*> images;
    images.reserve(paths.size());

    stbi_set_flip_vertically_on_load(true);

    // Загружаем все изображения.
    for (const std::string& path : paths) {
        int width = 0;
        int height = 0;

        unsigned char* pixels = stbi_load(
            path.c_str(),
            &width,
            &height,
            nullptr,
            STBI_rgb_alpha
        );

        if (!pixels) {
            std::cerr << "Failed to load atlas texture: "
                      << path << '\n';

            for (unsigned char* image : images) {
                stbi_image_free(image);
            }

            return false;
        }

        if (width != SOURCE_WIDTH || height != ATLAS_HEIGHT) {
            std::cerr << "Invalid texture size: "
                      << path
                      << ". Expected "
                      << SOURCE_WIDTH << "x" << ATLAS_HEIGHT
                      << ", got "
                      << width << "x" << height << '\n';

            stbi_image_free(pixels);

            for (unsigned char* image : images) {
                stbi_image_free(image);
            }

            return false;
        }

        images.push_back(pixels);
    }

    // Создаём пиксельные данные общего атласа.
    std::vector<unsigned char> atlasPixels(
        static_cast<size_t>(atlasWidth) *
        ATLAS_HEIGHT *
        CHANNELS
    );

    const int sourceRowSize = SOURCE_WIDTH * CHANNELS;
    const int atlasRowSize = atlasWidth * CHANNELS;

    // Копируем изображения по горизонтали.
    for (size_t imageIndex = 0;
         imageIndex < images.size();
         ++imageIndex) {

        const int offsetX =
            static_cast<int>(imageIndex) * SOURCE_WIDTH;

        for (int y = 0; y < ATLAS_HEIGHT; ++y) {
            const unsigned char* source =
                images[imageIndex] + y * sourceRowSize;

            unsigned char* destination =
                atlasPixels.data() +
                y * atlasRowSize +
                offsetX * CHANNELS;

            std::copy_n(
                source,
                sourceRowSize,
                destination
            );
        }
    }

    // Исходные изображения больше не нужны.
    for (unsigned char* image : images) {
        stbi_image_free(image);
    }

    // Загружаем готовый атлас в GPU.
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
        atlasWidth,
        ATLAS_HEIGHT,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        atlasPixels.data()
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Texture atlas created: "
              << atlasWidth << "x" << ATLAS_HEIGHT
              << " (" << paths.size() << " files)\n";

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
