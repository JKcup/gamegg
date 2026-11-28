#include "render/shader.h"

#include <iostream>

GLuint Shader::Compile(GLenum type, const std::string& source) {
    GLuint shader = glCreateShader(type);

    const char* code = source.c_str();

    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char log[512]{};

        glGetShaderInfoLog(
            shader,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << "Shader compilation error:\n"
                  << log << '\n';

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

bool Shader::Create(
    const std::string& vertexSource,
    const std::string& fragmentSource
) {
    GLuint vertex = Compile(GL_VERTEX_SHADER, vertexSource);

    if (!vertex)
        return false;

    GLuint fragment = Compile(GL_FRAGMENT_SHADER, fragmentSource);

    if (!fragment) {
        glDeleteShader(vertex);
        return false;
    }

    ID = glCreateProgram();

    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);

    glLinkProgram(ID);

    GLint success = GL_FALSE;

    glGetProgramiv(ID, GL_LINK_STATUS, &success);

    if (!success) {
        char log[512]{};

        glGetProgramInfoLog(
            ID,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << "Shader linking error:\n"
                  << log << '\n';

        glDeleteProgram(ID);
        ID = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return ID != 0;
}

void Shader::Use() const {
    glUseProgram(ID);
}

void Shader::Destroy() {
    if (ID != 0) {
        glDeleteProgram(ID);
        ID = 0;
    }
}