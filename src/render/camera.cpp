
#include "render/camera.h"

#include <cmath>

Vec3 Camera::GetForward() const {
    const float pitch = rotation.x;
    const float yaw = rotation.y;

    return {
        std::cos(pitch) * std::sin(yaw),
        std::sin(pitch),
        -std::cos(pitch) * std::cos(yaw)
    };
}

Mat4 Camera::GetViewMatrix() const {
    const Vec3 forward = GetForward();
    const Vec3 worldUp{0.0f, 1.0f, 0.0f};

    const Vec3 right =
        Vec3::Cross(forward, worldUp).Normalize();

    const Vec3 up =
        Vec3::Cross(right, forward).Normalize();

    Mat4 view = Mat4::Identity();

    view.At(0, 0) = right.x;
    view.At(0, 1) = right.y;
    view.At(0, 2) = right.z;
    view.At(0, 3) = static_cast<float>(
        -(right.x * position.x +
          right.y * position.y +
          right.z * position.z)
    );

    view.At(1, 0) = up.x;
    view.At(1, 1) = up.y;
    view.At(1, 2) = up.z;
    view.At(1, 3) = static_cast<float>(
        -(up.x * position.x +
          up.y * position.y +
          up.z * position.z)
    );

    view.At(2, 0) = -forward.x;
    view.At(2, 1) = -forward.y;
    view.At(2, 2) = -forward.z;
    view.At(2, 3) = static_cast<float>(
        forward.x * position.x +
        forward.y * position.y +
        forward.z * position.z
    );

    return view;
}

Mat4 Camera::GetProjectionMatrix(float aspectRatio) const {
    constexpr float PI = 3.14159265358979323846f;

    const float fovRadians = fov * PI / 180.0f;

    return Mat4::Perspective(
        fovRadians,
        aspectRatio,
        nearPlane,
        farPlane
    );
}

void Camera::SetPosition(const DVec3& pos) {
    position = pos;
}

void Camera::Move(const Vec3& offset) {
    position.x += static_cast<double>(offset.x);
    position.y += static_cast<double>(offset.y);
    position.z += static_cast<double>(offset.z);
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

const DVec3& Camera::GetPosition() const {
    return position;
}

Mat4 Camera::GetRotationMatrix() const {
    const Vec3 forward = GetForward();
    const Vec3 worldUp{0.0f, 1.0f, 0.0f};

    const Vec3 right =
        Vec3::Cross(forward, worldUp).Normalize();

    const Vec3 up =
        Vec3::Cross(right, forward).Normalize();

    Mat4 view = Mat4::Identity();

    view.At(0, 0) = right.x;
    view.At(0, 1) = right.y;
    view.At(0, 2) = right.z;

    view.At(1, 0) = up.x;
    view.At(1, 1) = up.y;
    view.At(1, 2) = up.z;

    view.At(2, 0) = -forward.x;
    view.At(2, 1) = -forward.y;
    view.At(2, 2) = -forward.z;

    return view;
}