#include "math/mat4.h"
#include "math/vec4.h"
#include <cassert>
#include <cmath>

Mat4 Mat4::Identity() {
    Mat4 rec;
    rec.data[0] = rec.data[5] = rec.data[10] = rec.data[15] = 1.0f;
    return rec;
}

float& Mat4::At(int row, int col) {
    assert(row >= 0 && row < 4);
    assert(col >= 0 && col < 4);

    return data[row * 4 + col];
}

const float& Mat4::At(int row, int col) const {
    assert(row >= 0 && row < 4);
    assert(col >= 0 && col < 4);

    return data[row * 4 + col];
}

Mat4 Mat4::operator*(const Mat4& other) const {
    Mat4 result;

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            for (int k = 0; k < 4; k++) {
                result.At(row, col) +=
                    At(row, k) * other.At(k, col);
            }
        }
    }

    return result;
};

Vec4 Mat4::operator*(const Vec4& vec) const {
    Vec4 result{};

    result.x =
        At(0, 0) * vec.x +
        At(0, 1) * vec.y +
        At(0, 2) * vec.z +
        At(0, 3) * vec.w;

    result.y =
        At(1, 0) * vec.x +
        At(1, 1) * vec.y +
        At(1, 2) * vec.z +
        At(1, 3) * vec.w;

    result.z =
        At(2, 0) * vec.x +
        At(2, 1) * vec.y +
        At(2, 2) * vec.z +
        At(2, 3) * vec.w;

    result.w =
        At(3, 0) * vec.x +
        At(3, 1) * vec.y +
        At(3, 2) * vec.z +
        At(3, 3) * vec.w;

    return result;
}

Mat4 Mat4::Perspective(
    float fov,
    float aspectRatio,
    float nearPlane,
    float farPlane
) {
    Mat4 result{};

    float tanHalfFov = std::tan(fov * 0.5f);

    result.At(0, 0) = 1.0f / (aspectRatio * tanHalfFov);
    result.At(1, 1) = 1.0f / tanHalfFov;

    result.At(2, 2) =
        -(farPlane + nearPlane) / (farPlane - nearPlane);

    result.At(2, 3) =
        -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);

    result.At(3, 2) = -1.0f;

    return result;
}