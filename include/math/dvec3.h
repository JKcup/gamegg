#pragma once

struct DVec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    DVec3 operator+(const DVec3& other) const;
    DVec3 operator-(const DVec3& other) const;
    DVec3 operator*(double value) const;

    double Length() const;
    DVec3 Normalize() const;
    static double Dot(const DVec3& a, const DVec3& b);
    static DVec3 Cross(const DVec3& a, const DVec3& b);
};