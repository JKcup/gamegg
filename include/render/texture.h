#pragma once

#include <glad/gl.h>
#include <string>

class Texture2D {
private:
    GLuint ID = 0;

public:
    ~Texture2D();

    bool Load(const std::string& path);

    bool LoadAtlas(
        const std::string& basePath,
        const std::string& stonePath
    );

    void Bind(GLuint unit = 0) const;
    void Destroy();
};