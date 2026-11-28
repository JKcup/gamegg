#pragma once

#include <glad/gl.h>
#include <string>

class Shader {
private:
    GLuint Compile(GLenum type, const std::string& source);

public:
    GLuint ID = 0;

    bool Create(
        const std::string& vertexSource,
        const std::string& fragmentSource
    );

    void Use() const;
    void Destroy();
};