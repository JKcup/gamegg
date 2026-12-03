
#pragma once

#include "math/mat4.h"
#include "math/vec3.h"
#include "math/DVec3.h"

class Camera {
private:
    DVec3 position{};
    Vec3 rotation{};

    float fov = 70.0f;
    float nearPlane = 0.1f;
    float farPlane = 200.0f;

public:
    Vec3 GetForward() const;

    Mat4 GetViewMatrix() const;
    Mat4 GetProjectionMatrix(float aspectRatio) const;
    Mat4 GetRotationMatrix() const;

    void SetPosition(const DVec3& pos);
    void Move(const Vec3& offset);
    void Rotate(float pitch, float yaw);

    const DVec3& GetPosition() const;
};
