#pragma once
#include "core/Math.hpp"

namespace lab {
// Gerstner-style analytic wave field; not a fluid solver. Parameters also uploaded to GLSL.
struct Wave {
    float dx, dz, amplitude, wavelength, speed;
};
inline constexpr std::array<Wave, 4> waves{{{0.94f, 0.342f, 0.16f, 5.8f, 1.25f},
                                            {-0.6f, 0.8f, 0.09f, 3.1f, 1.0f},
                                            {0.3f, -0.954f, 0.045f, 1.7f, 0.8f},
                                            {0.8f, 0.6f, 0.025f, 0.85f, 0.6f}}};
struct WaterSample {
    Vec3 position, dx, dz, normal;
};
inline WaterSample sampleWater(float x, float z, float time, float amplitude = 1) {
    WaterSample s{{x, 0, z}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}};
    for (auto w : waves) {
        float n = std::hypot(w.dx, w.dz);
        w.dx /= n;
        w.dz /= n;
        float k = 2 * pi / w.wavelength, a = w.amplitude * amplitude;
        float phase = k * (w.dx * x + w.dz * z) - w.speed * time;
        float c = std::cos(phase), sn = std::sin(phase), q = 0.35f;
        s.position = s.position + Vec3{q * a * w.dx * c, a * sn, q * a * w.dz * c};
        s.dx = s.dx + Vec3{-q * a * k * w.dx * w.dx * sn, a * k * w.dx * c, -q * a * k * w.dz * w.dx * sn};
        s.dz = s.dz + Vec3{-q * a * k * w.dx * w.dz * sn, a * k * w.dz * c, -q * a * k * w.dz * w.dz * sn};
    }
    s.normal = normalized(cross(s.dz, s.dx));
    return s;
}
} // namespace lab
