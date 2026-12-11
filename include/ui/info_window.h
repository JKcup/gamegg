
#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <glad/gl.h>

#include <string>
#include <vector>

class InfoWindow {
private:
    struct TextLine {
        std::string text;
        GLuint texture = 0;
        int width = 0;
        int height = 0;
    };

    TTF_Font* font = nullptr;

    GLuint shaderProgram = 0;
    GLuint VAO = 0;
    GLuint VBO = 0;

    GLint colorLocation = -1;
    GLint useTextureLocation = -1;

    std::vector<TextLine> lines;

    bool visible = false;

    int padding = 12;
    int lineSpacing = 5;

    bool CreateShader();
    bool CreateTextTexture(TextLine& line);
    void DestroyTextTextures();

    void DrawQuad(
        float x,
        float y,
        float width,
        float height,
        int screenWidth,
        int screenHeight,
        GLuint texture,
        bool useTexture
    );

public:
    InfoWindow() = default;
    ~InfoWindow();

    InfoWindow(const InfoWindow&) = delete;
    InfoWindow& operator=(const InfoWindow&) = delete;

    bool Initialize(
        const std::string& fontPath,
        int fontSize = 16
    );

    void SetLines(const std::vector<std::string>& newLines);

    void SetVisible(bool value);
    void Toggle();

    bool IsVisible() const;

    void Render(int screenWidth, int screenHeight);

    void Destroy();
};
