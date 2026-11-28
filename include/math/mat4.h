#pragma once
#include<array>
#include"vec4.h"

struct Mat4 {
    std::array<float, 16> data{};

    static Mat4 Identity();

    float& At(int row, int col);
    const float& At(int row, int col) const;
    Mat4 operator*(const Mat4& other) const;
    Vec4 operator*(const Vec4& vec) const;

    static Mat4 Perspective(
        float fov,
        float aspectRatio,
        float nearPlane,
        float farPlane
    );
};