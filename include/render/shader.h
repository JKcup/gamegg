
#pragma once

#include <glad/gl.h>

#include <string>

class Shader {
private:
    GLuint Compile(GLenum type, const std::string& source);

    bool LoadSource(
        const std::string& path,
        std::string& source
    );

public:
    GLuint ID = 0;

    // Создание из готового GLSL-кода
    bool Create(
        const std::string& vertexSource,
        const std::string& fragmentSource
    );

    // Создание из файлов
    bool CreateFromFiles(
        const std::string& vertexPath,
        const std::string& fragmentPath
    );

    void Use() const;
    void Destroy();
};
