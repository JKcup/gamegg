#include "render/camera.h"
#include <cmath>

Vec3 Camera::GetForward() const {
    float pitch = rotation.x;
    float yaw = rotation.y;

    return {
        std::cos(pitch) * std::sin(yaw),
        std::sin(pitch),
        -std::cos(pitch) * std::cos(yaw)
    };
}

Mat4 Camera::GetViewMatrix() const {
    Vec3 forward = GetForward();
    Vec3 worldUp{0.0f, 1.0f, 0.0f};

    Vec3 right = Vec3::Cross(forward, worldUp).Normalize();
    Vec3 up = Vec3::Cross(right, forward).Normalize();

    Mat4 view = Mat4::Identity();

    view.At(0, 0) = right.x;
    view.At(0, 1) = right.y;
    view.At(0, 2) = right.z;
    view.At(0, 3) = -Vec3::Dot(right, position);

    view.At(1, 0) = up.x;
    view.At(1, 1) = up.y;
    view.At(1, 2) = up.z;
    view.At(1, 3) = -Vec3::Dot(up, position);

    view.At(2, 0) = -forward.x;
    view.At(2, 1) = -forward.y;
    view.At(2, 2) = -forward.z;
    view.At(2, 3) = Vec3::Dot(forward, position);

    return view;
}

Mat4 Camera::GetProjectionMatrix(float aspectRatio) const {
    constexpr float PI = 3.14159265358979323846f;

    float fovRadians = fov * PI / 180.0f;

    return Mat4::Perspective(
        fovRadians,
        aspectRatio,
        nearPlane,
        farPlane
    );
}

void Camera::SetPosition(const Vec3& pos) {
    position = pos;
}

void Camera::Move(const Vec3& offset) {
    position = position + offset;
}

void Camera::Rotate(float pitch, float yaw) {
    rotation.x += pitch;
    rotation.y += yaw;

    constexpr float limit = 1.57079632679f - 0.01f;

    if (rotation.x > limit)
        rotation.x = limit;

    if (rotation.x < -limit)
        rotation.x = -limit;
}

const Vec3& Camera::GetPosition() const {
    return position;
}