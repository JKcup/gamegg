#pragma once
#include "math/mat4.h"
#include "math/vec3.h"

class Camera {
private:
    Vec3 position{};
    Vec3 rotation{};

    float fov = 70.0f;
    float nearPlane = 0.1f;
    float farPlane = 200.0f;

public:
    Vec3 GetForward() const;

    Mat4 GetViewMatrix() const;
    Mat4 GetProjectionMatrix(float aspectRatio) const;

    void SetPosition(const Vec3& pos);
    void Move(const Vec3& offset);
    void Rotate(float pitch, float yaw);
    const Vec3& GetPosition() const;
};