#define STB_IMAGE_IMPLEMENTATION
#include "vendor/stb_image.h"

#include "render/texture.h"

#include <iostream>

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

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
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