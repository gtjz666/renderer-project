#include "core/Math.hpp"
#include "core/Model.hpp"
#include "simulation/Water.hpp"
#include <iostream>
#include <stdexcept>
using namespace lab;
static void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
int main() {
    try {
        auto model = loadTestModel(
            std::filesystem::path(std::u8string(reinterpret_cast<const char8_t *>(LAB_MODEL_PATH))));
        require(model.positions.size() == 35947 && model.faces.size() == 69451, "Pinned bunny topology");
        float bottom = 1e6f, top = -1e6f;
        for (size_t i = 0; i < model.positions.size(); ++i) {
            bottom = std::min(bottom, model.positions[i].y);
            top = std::max(top, model.positions[i].y);
            require(std::isfinite(model.normals[i].y), "Finite model normals");
        }
        require(std::abs(top - bottom - 3.4f) < 1e-4f, "Common model normalization");
        Camera c;
        c.yaw = -90;
        c.pitch = 0;
        require(length(c.forward() - Vec3{0, 0, -1}) < 1e-5f, "Camera forward convention");
        require(length(c.right() - Vec3{1, 0, 0}) < 1e-5f, "Camera right convention");
        Vec3 origin = c.position;
        c.move(c.forward() + c.right(), 3, 1);
        require(std::abs(length(c.position - origin) - 3) < 1e-5f, "Diagonal motion speed");
        Camera a, b;
        for (int i = 0; i < 30; ++i)
            a.move(a.forward(), 3, 1.f / 30);
        for (int i = 0; i < 120; ++i)
            b.move(b.forward(), 3, 1.f / 120);
        require(length(a.position - b.position) < 1e-3f, "Frame independent translation");
        c.rotate(0, 2000);
        require(c.pitch == -89, "Pitch clamping");
        auto p = perspective(60, 16.f / 9, .1f, 120);
        auto ndc = [&](float z) { return (p.v[10] * z + p.v[14]) / (-z); };
        require(std::abs(ndc(-.1f) + 1) < 1e-5f && std::abs(ndc(-120) - 1) < 1e-5f,
                "Projection depth endpoints");
        bool rejected = false;
        try {
            perspective(60, 0, .1f, 120);
        } catch (const std::invalid_argument &) {
            rejected = true;
        }
        require(rejected, "Invalid aspect rejected");
        for (float time : {0.f, .7f, 8.f})
            for (float x : {-3.f, .2f, 6.f}) {
                auto s = sampleWater(x, 1.2f, time);
                float e = .001f;
                Vec3 dx =
                    (sampleWater(x + e, 1.2f, time).position - sampleWater(x - e, 1.2f, time).position) /
                    (2 * e);
                Vec3 dz =
                    (sampleWater(x, 1.2f + e, time).position - sampleWater(x, 1.2f - e, time).position) /
                    (2 * e);
                require(length(dx - s.dx) < .002f && length(dz - s.dz) < .002f,
                        "Analytic wave derivatives match finite differences");
                require(std::abs(length(s.normal) - 1) < 1e-5f && s.normal.y > 0,
                        "Water normal finite, unit and upward");
                auto flat = sampleWater(x, 1.2f, time, 0);
                require(std::abs(flat.position.y) < 1e-7f && length(flat.normal - Vec3{0, 1, 0}) < 1e-6f,
                        "Zero amplitude flat surface");
            }
        std::cout << "Camera, projection and analytic-wave invariants passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
