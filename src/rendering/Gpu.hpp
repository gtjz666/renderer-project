#pragma once
#include "core/Math.hpp"
#include <filesystem>
#include <glad/gl.h>
#include <string>
#include <utility>
#include <vector>

namespace lab {
struct Vertex {
    Vec3 position, normal, color;
};
class Program {
  public:
    GLuint id = 0;
    Program(const std::filesystem::path &vertex, const std::filesystem::path &fragment);
    ~Program() {
        if (id)
            glDeleteProgram(id);
    }
    Program(const Program &) = delete;
    Program &operator=(const Program &) = delete;
    void use() const {
        glUseProgram(id);
    }
    void set(const char *name, int n) const {
        glUniform1i(glGetUniformLocation(id, name), n);
    }
    void set(const char *name, float n) const {
        glUniform1f(glGetUniformLocation(id, name), n);
    }
    void set(const char *name, Vec3 v) const {
        glUniform3f(glGetUniformLocation(id, name), v.x, v.y, v.z);
    }
    void set(const char *name, const Mat4 &m) const {
        glUniformMatrix4fv(glGetUniformLocation(id, name), 1, GL_FALSE, m.v.data());
    }
};
struct Mesh {
    GLuint vao = 0, vbo = 0;
    int count = 0;
    explicit Mesh(const std::vector<Vertex> &data);
    ~Mesh() {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    void draw() const {
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, count);
    }
};
struct Target {
    GLuint fbo = 0, color = 0, normal = 0, depth = 0;
    int width = 0, height = 0;
    Target() = default;
    ~Target() {
        release();
    }
    Target(const Target &) = delete;
    Target &operator=(const Target &) = delete;
    void release();
    void resize(int w, int h, bool depthOnly = false);
    void bind() const {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, width, height);
    }
};
void texture(int unit, GLuint tex);
void capturePng(const std::filesystem::path &path, int width, int height);
std::vector<Vertex> makeScene(const std::filesystem::path& model);
std::vector<Vertex> makeWater(int divisions);
} // namespace lab
