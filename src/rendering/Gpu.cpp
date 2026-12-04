#define GLAD_GL_IMPLEMENTATION
#include "rendering/Gpu.hpp"
#include "core/Model.hpp"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <fstream>
#include <sstream>
#include <stb_image_write.h>
#include <stdexcept>

namespace lab {
static GLuint compile(GLenum type, const std::filesystem::path &path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Cannot read shader: " + path.filename().string());
    std::stringstream text;
    text << in.rdbuf();
    auto source = text.str();
    const char *p = source.c_str();
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    int ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[8192];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        glDeleteShader(s);
        throw std::runtime_error(path.filename().string() + ": " + log);
    }
    return s;
}
Program::Program(const std::filesystem::path &vertex, const std::filesystem::path &fragment) {
    GLuint v = compile(GL_VERTEX_SHADER, vertex), f = 0;
    try {
        f = compile(GL_FRAGMENT_SHADER, fragment);
    } catch (...) {
        glDeleteShader(v);
        throw;
    }
    id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    int ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[8192];
        glGetProgramInfoLog(id, sizeof log, nullptr, log);
        glDeleteProgram(id);
        id = 0;
        throw std::runtime_error(log);
    }
}
Mesh::Mesh(const std::vector<Vertex> &data) : count(static_cast<int>(data.size())) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(Vertex)), data.data(),
                 GL_STATIC_DRAW);
    for (int i = 0; i < 3; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void *>(static_cast<uintptr_t>(i * sizeof(Vec3))));
    }
}
void Target::release() {
    glDeleteTextures(1, &color);
    glDeleteTextures(1, &normal);
    glDeleteTextures(1, &depth);
    glDeleteFramebuffers(1, &fbo);
    color = normal = depth = fbo = 0;
}
void Target::resize(int w, int h, bool depthOnly) {
    if (w == width && h == height && fbo)
        return;
    release();
    width = w;
    height = h;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    auto alloc = [&](GLuint &t, int internal, GLenum format, GLenum type) {
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, format, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    alloc(depth, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    if (depthOnly) {
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
    } else {
        alloc(color, GL_RGBA16F, GL_RGBA, GL_FLOAT);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
        alloc(normal, GL_RGBA16F, GL_RGBA, GL_FLOAT);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normal, 0);
        GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        glDrawBuffers(2, buffers);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Incomplete framebuffer");
}
void texture(int unit, GLuint tex) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, tex);
}
void capturePng(const std::filesystem::path &path, int width, int height) {
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    std::ofstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open PNG output");
    auto write = [](void *context, void *data, int size) {
        static_cast<std::ofstream *>(context)->write(static_cast<char *>(data), size);
    };
    if (!stbi_write_png_to_func(write, &file, width, height, 3, pixels.data(), width * 3) || !file)
        throw std::runtime_error("PNG write failed");
}
static void triangle(std::vector<Vertex> &v, Vec3 a, Vec3 b, Vec3 c, Vec3 n, Vec3 color) {
    v.push_back({a, n, color});
    v.push_back({b, n, color});
    v.push_back({c, n, color});
}
static void box(std::vector<Vertex> &out, Vec3 center, Vec3 size, Vec3 color) {
    Vec3 p[8];
    for (int i = 0; i < 8; ++i)
        p[i] = center + Vec3{(i & 1 ? .5f : -.5f) * size.x, (i & 2 ? .5f : -.5f) * size.y,
                             (i & 4 ? .5f : -.5f) * size.z};
    int faces[6][4] = {{0, 4, 6, 2}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 2, 3, 1}, {4, 5, 7, 6}};
    Vec3 normals[6] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
    for (int i = 0; i < 6; ++i) {
        auto f = faces[i];
        triangle(out, p[f[0]], p[f[1]], p[f[2]], normals[i], color);
        triangle(out, p[f[0]], p[f[2]], p[f[3]], normals[i], color);
    }
}
static void radial(std::vector<Vertex> &out, Vec3 center, float bottom, float top, float height, Vec3 color,
                   int segments = 16) {
    for (int i = 0; i < segments; ++i) {
        float a = 2 * pi * i / segments, b = 2 * pi * (i + 1) / segments;
        Vec3 n = normalized({std::cos((a + b) / 2), (bottom - top) / height, std::sin((a + b) / 2)});
        Vec3 p = center + Vec3{bottom * std::cos(a), 0, bottom * std::sin(a)},
             q = center + Vec3{bottom * std::cos(b), 0, bottom * std::sin(b)},
             r = center + Vec3{top * std::cos(b), height, top * std::sin(b)},
             s = center + Vec3{top * std::cos(a), height, top * std::sin(a)};
        triangle(out, p, q, r, n, color);
        triangle(out, p, r, s, n, color);
        triangle(out, center + Vec3{0, height, 0}, s, r, {0, 1, 0}, color);
    }
}
std::vector<Vertex> makeScene(const std::filesystem::path &path) {
    std::vector<Vertex> v;
    // Neutral tiled floor and small support shared by all demos.
    for (int z = -8; z < 8; ++z)
        for (int x = -8; x < 8; ++x) {
            float c = (x + z) % 2 == 0 ? .36f : .40f;
            box(v, {x + .5f, -.22f, z + .5f}, {1, .12f, 1}, {c, c + .04f, c + .06f});
        }
    radial(v, {0, -.16f, 0}, 1.9f, 1.9f, .18f, {.22f, .29f, .34f}, 64);
    auto model = loadTestModel(path);
    for (auto face : model.faces)
        for (int i : face)
            v.push_back({model.positions[i], model.normals[i], {.64f, .72f, .77f}});
    return v;
}
std::vector<Vertex> makeWater(int divisions) {
    std::vector<Vertex> v;
    v.reserve(static_cast<size_t>(divisions) * divisions * 6);
    auto p = [&](int x, int z) { return Vec3{-13 + 26.f * x / divisions, 0, -13 + 26.f * z / divisions}; };
    for (int z = 0; z < divisions; ++z)
        for (int x = 0; x < divisions; ++x) {
            triangle(v, p(x, z), p(x, z + 1), p(x + 1, z + 1), {0, 1, 0}, {});
            triangle(v, p(x, z), p(x + 1, z + 1), p(x + 1, z), {0, 1, 0}, {});
        }
    return v;
}
} // namespace lab
