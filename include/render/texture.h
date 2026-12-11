
#pragma once

#include <glad/gl.h>

#include <string>
#include <vector>

class Texture2D {
private:
    GLuint ID = 0;

public:
    ~Texture2D();

    bool Load(const std::string& path);

    bool LoadAtlas(const std::vector<std::string>& paths);

    void Bind(GLuint unit = 0) const;
    void Destroy();
};
