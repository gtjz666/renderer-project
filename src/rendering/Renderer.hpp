#pragma once
#include "rendering/Gpu.hpp"
#include <memory>

namespace lab {
struct Settings {
    bool toon = true, outline = true, water = true, reflection = true, shadows = true, foam = true,
         paused = false;
    int bands = 3, quality = 2;
    float outlineWidth = 1.2f, amplitude = 1, distortion = .025f, exposure = 1.15f;
    float scale = 1, reflectionScale = .65f;
    void preset(int q) {
        quality = q;
        scale = q == 0 ? .65f : q == 1 ? .85f : 1.f;
        reflectionScale = q == 0 ? .3f : q == 1 ? .45f : .65f;
    }
};
class Renderer {
    Program scene, shadowProgram, sky, waterProgram, post;
    Mesh terrain;
    std::unique_ptr<Mesh> water;
    Target opaque, combined, reflection, shadow;
    GLuint fullscreen = 0;
    int lastQuality = -1;
    struct Query {
        GLuint ids[12]{};
        bool pending = false;
    };
    std::array<Query, 5> queries{};
    int queryIndex = 0;
    Query *current = nullptr;
    void stamp(int index);
    void skyPass(const Camera &c, const Mat4 &view, Vec3 up, float aspect);
    void scenePass(const Camera &c, const Mat4 &vp, const Mat4 &lightVP, const Settings &s, bool clip);

  public:
    std::array<double, 6> gpuMs{};
    bool gpuReady = false;
    int gpuSamples = 0;
    int width = 0, height = 0, drawCalls = 0;
    size_t triangles = 0;
    explicit Renderer(const std::filesystem::path &shaderRoot);
    ~Renderer();
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    void render(const Camera &camera, const Settings &settings, float time, int outputW, int outputH);
};
} // namespace lab
