#pragma once

#include <glad/gl.h>
#include <string>

class Texture2D {
private:
    GLuint ID = 0;

public:
    ~Texture2D();

    bool Load(const std::string& path);

    void Bind(GLuint unit = 0) const;

    void Destroy();
};