
#include "ui/info_window.h"

#include <iostream>
#include <cstring>

namespace {

const char* vertexShaderSource = R"(
#version 330 core

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aUV;

out vec2 texCoord;

void main() {
    texCoord = aUV;
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core

in vec2 texCoord;

out vec4 FragColor;

uniform vec4 color;
uniform sampler2D textTexture;
uniform bool useTexture;

void main() {
    if (useTexture) {
        FragColor = texture(textTexture, texCoord) * color;
    } else {
        FragColor = color;
    }
}
)";

GLuint CompileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);

        std::cerr << "InfoWindow shader error:\n"
                  << log << '\n';

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

}

InfoWindow::~InfoWindow() {
    Destroy();
}

bool InfoWindow::Initialize(
    const std::string& fontPath,
    int fontSize
) {
    if (!TTF_WasInit()) {
        if (!TTF_Init()) {
            std::cerr << "TTF_Init failed: "
                      << SDL_GetError() << '\n';
            return false;
        }
    }

    font = TTF_OpenFont(fontPath.c_str(), fontSize);

    if (!font) {
        std::cerr << "Failed to open font: "
                  << SDL_GetError() << '\n';
        return false;
    }

    if (!CreateShader()) {
        return false;
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(float) * 24,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(float) * 4,
        nullptr
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(float) * 4,
        reinterpret_cast<void*>(sizeof(float) * 2)
    );
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glUseProgram(shaderProgram);

    colorLocation = glGetUniformLocation(
        shaderProgram,
        "color"
    );

    useTextureLocation = glGetUniformLocation(
        shaderProgram,
        "useTexture"
    );

    GLint textureLocation = glGetUniformLocation(
        shaderProgram,
        "textTexture"
    );

    glUniform1i(textureLocation, 0);

    glUseProgram(0);

    return true;
}

bool InfoWindow::CreateShader() {
    GLuint vertex = CompileShader(
        GL_VERTEX_SHADER,
        vertexShaderSource
    );

    if (!vertex)
        return false;

    GLuint fragment = CompileShader(
        GL_FRAGMENT_SHADER,
        fragmentShaderSource
    );

    if (!fragment) {
        glDeleteShader(vertex);
        return false;
    }

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertex);
    glAttachShader(shaderProgram, fragment);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(
        shaderProgram,
        GL_LINK_STATUS,
        &success
    );

    if (!success) {
        char log[1024]{};

        glGetProgramInfoLog(
            shaderProgram,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << "InfoWindow program error:\n"
                  << log << '\n';

        glDeleteProgram(shaderProgram);
        shaderProgram = 0;

        return false;
    }

    return true;
}

bool InfoWindow::CreateTextTexture(TextLine& line) {
    SDL_Color textColor{255, 255, 255, 255};

    SDL_Surface* rendered = TTF_RenderText_Blended(
        font,
        line.text.c_str(),
        line.text.size(),
        textColor
    );

    if (!rendered) {
        std::cerr << "Text rendering failed: "
                  << SDL_GetError() << '\n';
        return false;
    }

    SDL_Surface* converted = SDL_ConvertSurface(
        rendered,
        SDL_PIXELFORMAT_RGBA32
    );

    SDL_DestroySurface(rendered);

    if (!converted) {
        std::cerr << "Surface conversion failed: "
                  << SDL_GetError() << '\n';
        return false;
    }

    glGenTextures(1, &line.texture);
    glBindTexture(GL_TEXTURE_2D, line.texture);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(
        GL_UNPACK_ROW_LENGTH,
        converted->pitch / 4
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        converted->w,
        converted->h,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        converted->pixels
    );

    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    line.width = converted->w;
    line.height = converted->h;

    glBindTexture(GL_TEXTURE_2D, 0);

    SDL_DestroySurface(converted);

    return true;
}

void InfoWindow::DestroyTextTextures() {
    for (TextLine& line : lines) {
        if (line.texture) {
            glDeleteTextures(1, &line.texture);
            line.texture = 0;
        }
    }

    lines.clear();
}


void InfoWindow::SetLines(
    const std::vector<std::string>& newLines
) {
    if (!font)
        return;

    if (lines.size() == newLines.size()) {
        bool identical = true;

        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].text != newLines[i]) {
                identical = false;
                break;
            }
        }

        if (identical)
            return;
    }

    DestroyTextTextures();

    for (const std::string& text : newLines) {
        TextLine line;
        line.text = text;

        // Пустая строка используется как вертикальный отступ.
        if (text.empty()) {
            line.height = TTF_GetFontLineSkip(font);
            lines.push_back(line);
            continue;
        }

        if (CreateTextTexture(line)) {
            lines.push_back(line);
        }
    }
}


void InfoWindow::SetVisible(bool value) {
    visible = value;
}

void InfoWindow::Toggle() {
    visible = !visible;
}

bool InfoWindow::IsVisible() const {
    return visible;
}

void InfoWindow::DrawQuad(
    float x,
    float y,
    float width,
    float height,
    int screenWidth,
    int screenHeight,
    GLuint texture,
    bool useTexture
) {
    float left = -1.0f + 2.0f * x / screenWidth;
    float right = -1.0f + 2.0f * (x + width) / screenWidth;

    float top = 1.0f - 2.0f * y / screenHeight;
    float bottom = 1.0f - 2.0f * (y + height) / screenHeight;

    const float vertices[] = {
        left,  top,    0.0f, 0.0f,
        right, top,    1.0f, 0.0f,
        right, bottom, 1.0f, 1.0f,

        left,  top,    0.0f, 0.0f,
        right, bottom, 1.0f, 1.0f,
        left,  bottom, 0.0f, 1.0f
    };

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        sizeof(vertices),
        vertices
    );

    glUniform1i(useTextureLocation, useTexture ? 1 : 0);

    if (useTexture) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
    }

    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void InfoWindow::Render(
    int screenWidth,
    int screenHeight
) {
    if (!visible || !shaderProgram || screenWidth <= 0 || screenHeight <= 0)
        return;

    int maxTextWidth = 0;
    int contentHeight = 0;

    for (const TextLine& line : lines) {
        if (line.width > maxTextWidth)
            maxTextWidth = line.width;

        contentHeight += line.height + lineSpacing;
    }

    if (!lines.empty())
        contentHeight -= lineSpacing;

    int panelWidth = maxTextWidth + padding * 2;
    int panelHeight = contentHeight + padding * 2;

    glUseProgram(shaderProgram);

    // Background

    glUniform4f(
        colorLocation,
        0.02f,
        0.02f,
        0.03f,
        0.82f
    );

    DrawQuad(
        10.0f,
        10.0f,
        static_cast<float>(panelWidth),
        static_cast<float>(panelHeight),
        screenWidth,
        screenHeight,
        0,
        false
    );

    // Text

    glUniform4f(
        colorLocation,
        1.0f,
        1.0f,
        1.0f,
        1.0f
    );

    float y = static_cast<float>(10 + padding);

    for (const TextLine& line : lines) {
        DrawQuad(
            static_cast<float>(10 + padding),
            y,
            static_cast<float>(line.width),
            static_cast<float>(line.height),
            screenWidth,
            screenHeight,
            line.texture,
            true
        );

        y += static_cast<float>(line.height + lineSpacing);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

void InfoWindow::Destroy() {
    DestroyTextTextures();

    if (VBO) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    if (shaderProgram) {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }

    if (font) {
        TTF_CloseFont(font);
        font = nullptr;
    }

    if (TTF_WasInit()) {
        TTF_Quit();
    }

    visible = false;
}
