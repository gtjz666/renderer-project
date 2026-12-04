#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace lab {
constexpr float pi = 3.14159265359f;
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 b) const {
        return {x + b.x, y + b.y, z + b.z};
    }
    Vec3 operator-(Vec3 b) const {
        return {x - b.x, y - b.y, z - b.z};
    }
    Vec3 operator*(float k) const {
        return {x * k, y * k, z * k};
    }
    Vec3 operator/(float k) const {
        return *this * (1 / k);
    }
};
inline float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(Vec3 a) {
    return std::sqrt(dot(a, a));
}
inline Vec3 normalized(Vec3 a) {
    float n = length(a);
    return n > 1e-8f ? a / n : Vec3{};
}
struct Mat4 {
    std::array<float, 16> v{};
    static Mat4 identity() {
        Mat4 m;
        m.v[0] = m.v[5] = m.v[10] = m.v[15] = 1;
        return m;
    }
    Mat4 operator*(const Mat4 &b) const {
        Mat4 r;
        for (int c = 0; c < 4; ++c)
            for (int row = 0; row < 4; ++row)
                for (int k = 0; k < 4; ++k)
                    r.v[c * 4 + row] += v[k * 4 + row] * b.v[c * 4 + k];
        return r;
    }
};
inline Mat4 perspective(float fov, float aspect, float nearZ, float farZ) {
    if (aspect <= 0 || nearZ <= 0 || farZ <= nearZ)
        throw std::invalid_argument("Invalid projection");
    Mat4 m;
    float f = 1 / std::tan(fov * pi / 360);
    m.v[0] = f / aspect;
    m.v[5] = f;
    m.v[10] = (farZ + nearZ) / (nearZ - farZ);
    m.v[11] = -1;
    m.v[14] = 2 * farZ * nearZ / (nearZ - farZ);
    return m;
}
inline Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up = {0, 1, 0}) {
    Vec3 f = normalized(target - eye), s = normalized(cross(f, up)), u = cross(s, f);
    Mat4 m = Mat4::identity();
    m.v[0] = s.x;
    m.v[4] = s.y;
    m.v[8] = s.z;
    m.v[1] = u.x;
    m.v[5] = u.y;
    m.v[9] = u.z;
    m.v[2] = -f.x;
    m.v[6] = -f.y;
    m.v[10] = -f.z;
    m.v[12] = -dot(s, eye);
    m.v[13] = -dot(u, eye);
    m.v[14] = dot(f, eye);
    return m;
}
inline Mat4 ortho(float s, float nearZ, float farZ) {
    Mat4 m = Mat4::identity();
    m.v[0] = m.v[5] = 1 / s;
    m.v[10] = -2 / (farZ - nearZ);
    m.v[14] = -(farZ + nearZ) / (farZ - nearZ);
    return m;
}
struct Camera {
    Vec3 position{5, 3.5f, 7};
    float yaw = -125.5f, pitch = -13.5f, fov = 42;
    Vec3 forward() const {
        float y = yaw * pi / 180, p = pitch * pi / 180;
        return normalized({std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)});
    }
    Vec3 right() const {
        return normalized(cross(forward(), {0, 1, 0}));
    }
    Mat4 view() const {
        return lookAt(position, position + forward());
    }
    void rotate(float dx, float dy) {
        yaw += dx;
        pitch = std::clamp(pitch - dy, -89.f, 89.f);
    }
    void move(Vec3 direction, float speed, float dt) {
        position = position + normalized(direction) * (speed * dt);
    }
};
} // namespace lab
