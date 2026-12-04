#include "rendering/Renderer.hpp"
#include "simulation/Water.hpp"
#include <string>

namespace lab {
static Vec3 sun() {
    return normalized({-.45f, .82f, .35f});
}
Renderer::Renderer(const std::filesystem::path &p)
    : scene(p / "rendering/scene.vert", p / "rendering/scene.frag"),
      shadowProgram(p / "rendering/scene.vert", p / "rendering/shadow.frag"),
      sky(p / "common/fullscreen.vert", p / "rendering/sky.frag"),
      waterProgram(p / "simulation/water.vert", p / "simulation/water.frag"),
      post(p / "common/fullscreen.vert", p / "stylization/post.frag"),
      terrain(makeScene(p.parent_path() / "assets/models/stanford-bunny.ply")) {
    glGenVertexArrays(1, &fullscreen);
    for (auto &q : queries)
        glGenQueries(12, q.ids);
}
Renderer::~Renderer() {
    for (auto &q : queries)
        glDeleteQueries(12, q.ids);
    glDeleteVertexArrays(1, &fullscreen);
}
void Renderer::stamp(int i) {
    if (current)
        glQueryCounter(current->ids[i], GL_TIMESTAMP);
}
void Renderer::skyPass(const Camera &c, const Mat4 &, Vec3 up, float aspect) {
    glDisable(GL_DEPTH_TEST);
    sky.use();
    Vec3 f = c.forward(), r = normalized(cross(f, up)), u = cross(r, f);
    sky.set("uForward", f);
    sky.set("uRight", r);
    sky.set("uUp", u);
    sky.set("uSun", sun());
    sky.set("uAspect", aspect);
    sky.set("uTanFov", std::tan(c.fov * pi / 360));
    glBindVertexArray(fullscreen);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    ++drawCalls;
    glEnable(GL_DEPTH_TEST);
}
void Renderer::scenePass(const Camera &c, const Mat4 &vp, const Mat4 &lightVP, const Settings &s, bool clip) {
    scene.use();
    scene.set("uVP", vp);
    scene.set("uLightVP", lightVP);
    scene.set("uEye", c.position);
    scene.set("uSun", sun());
    scene.set("uToon", s.toon ? 1 : 0);
    scene.set("uBands", s.bands);
    scene.set("uClip", clip ? 1 : 0);
    scene.set("uClipHeight", s.waterLevel);
    scene.set("uShadows", s.shadows ? 1 : 0);
    texture(0, shadow.depth);
    scene.set("uShadow", 0);
    terrain.draw();
    ++drawCalls;
}
void Renderer::render(const Camera &camera, const Settings &requested, float time, int outputW, int outputH) {
    Settings s = requested;
    s.toon = s.demo == 1 && s.toon;
    s.outline = s.demo == 1 && s.outline;
    s.water = s.demo == 2 && s.water;
    // Poll every slot without waiting; unavailable GPU data remains explicitly pending.
    for (auto &q : queries)
        if (q.pending) {
            GLint ready = 0;
            glGetQueryObjectiv(q.ids[11], GL_QUERY_RESULT_AVAILABLE, &ready);
            if (ready) {
                for (int i = 0; i < 6; ++i) {
                    GLuint64 a = 0, b = 0;
                    glGetQueryObjectui64v(q.ids[2 * i], GL_QUERY_RESULT, &a);
                    glGetQueryObjectui64v(q.ids[2 * i + 1], GL_QUERY_RESULT, &b);
                    gpuMs[i] = (b - a) / 1e6;
                }
                q.pending = false;
                gpuReady = true;
                ++gpuSamples;
            }
        }
    auto &q = queries[queryIndex];
    current = q.pending ? nullptr : &q;
    queryIndex = (queryIndex + 1) % queries.size();
    width = std::max(1, int(outputW * s.scale));
    height = std::max(1, int(outputH * s.scale));
    drawCalls = 0;
    opaque.resize(width, height);
    combined.resize(width, height);
    if (s.water)
        reflection.resize(std::max(1, int(width * s.reflectionScale)),
                          std::max(1, int(height * s.reflectionScale)));
    shadow.resize(s.quality == 0   ? 512
                  : s.quality == 1 ? 1024
                                   : 2048,
                  s.quality == 0   ? 512
                  : s.quality == 1 ? 1024
                                   : 2048,
                  true);
    if (s.water && lastQuality != s.quality) {
        water = std::make_unique<Mesh>(makeWater(s.quality == 0 ? 64 : s.quality == 1 ? 112 : 160));
        lastQuality = s.quality;
    }
    triangles = terrain.count / 3 + (s.water ? water->count / 3 : 0);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glDisable(GL_FRAMEBUFFER_SRGB);
    const float aspect = float(outputW) / outputH;
    Mat4 projection = perspective(camera.fov, aspect, .1f, 120);
    Mat4 lightVP = ortho(17, .1f, 60) * lookAt(sun() * 26, {0, 0, 0});
    stamp(10);
    stamp(0);
    shadow.bind();
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    if (s.shadows) {
        shadowProgram.use();
        shadowProgram.set("uVP", lightVP);
        shadowProgram.set("uLightVP", lightVP);
        terrain.draw();
        ++drawCalls;
    }
    stamp(1);
    Camera reflected = camera;
    reflected.position.y = 2 * s.waterLevel - camera.position.y;
    reflected.pitch = -camera.pitch;
    Mat4 reflectionView = lookAt(reflected.position, reflected.position + reflected.forward(), {0, -1, 0});
    Mat4 reflectionVP = projection * reflectionView;
    stamp(2);
    if (s.water && s.reflection) {
        reflection.bind();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        skyPass(reflected, reflectionView, {0, -1, 0}, aspect);
        scenePass(reflected, reflectionVP, lightVP, s, true);
    }
    stamp(3);
    stamp(4);
    opaque.bind();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    skyPass(camera, camera.view(), {0, 1, 0}, aspect);
    scenePass(camera, projection * camera.view(), lightVP, s, false);
    stamp(5);
    stamp(6);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, opaque.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, combined.fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT,
                      GL_NEAREST);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glDrawBuffer(GL_COLOR_ATTACHMENT1);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    combined.bind();
    GLenum attachments[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);
    if (s.water) {
        waterProgram.use();
        waterProgram.set("uVP", projection * camera.view());
        waterProgram.set("uReflectionVP", reflectionVP);
        waterProgram.set("uTime", time);
        waterProgram.set("uAmplitude", s.amplitude);
        waterProgram.set("uWaterLevel", s.waterLevel);
        waterProgram.set("uDistortion", s.distortion);
        waterProgram.set("uEye", camera.position);
        waterProgram.set("uSun", sun());
        waterProgram.set("uReflectionOn", s.reflection ? 1 : 0);
        waterProgram.set("uFoam", s.foam ? 1 : 0);
        for (size_t i = 0; i < waves.size(); ++i) {
            auto w = waves[i];
            std::string base = "[" + std::to_string(i) + "]";
            waterProgram.set(("uWaveDir" + base).c_str(), Vec3{w.dx, 0, w.dz});
            waterProgram.set(("uWaveParams" + base).c_str(), Vec3{w.amplitude, w.wavelength, w.speed});
        }
        texture(0, opaque.color);
        texture(1, opaque.depth);
        texture(2, reflection.color);
        waterProgram.set("uScene", 0);
        waterProgram.set("uDepth", 1);
        waterProgram.set("uReflection", 2);
        water->draw();
        ++drawCalls;
    }
    stamp(7);
    stamp(8);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, outputW, outputH);
    glDisable(GL_DEPTH_TEST);
    post.use();
    texture(0, combined.color);
    texture(1, combined.normal);
    texture(2, combined.depth);
    post.set("uColor", 0);
    post.set("uNormal", 1);
    post.set("uDepth", 2);
    post.set("uOutline", s.outline ? 1 : 0);
    post.set("uOutlineWidth", s.outlineWidth);
    post.set("uExposure", s.exposure);
    glBindVertexArray(fullscreen);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    ++drawCalls;
    stamp(9);
    // Slot 5 measures all rendering passes; UI, swap and allocations are excluded.
    // Total = first pass start to post end, with separate query objects to avoid overlap rules.
    if (current) {
        glQueryCounter(current->ids[11], GL_TIMESTAMP);
        current->pending = true;
    }
}
} // namespace lab
