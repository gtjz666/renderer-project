#pragma once
#include "core/Math.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace lab {
struct TestModel {
    std::vector<Vec3> positions, normals;
    std::vector<std::array<int, 3>> faces;
};
// Deliberately bounded loader for the pinned Stanford ASCII triangle PLY, not a general importer.
inline TestModel loadTestModel(const std::filesystem::path &path) {
    std::ifstream in(path);
    std::string line;
    size_t vertices = 0, faces = 0;
    bool ascii = false, header = false;
    if (!std::getline(in, line) || line != "ply")
        throw std::runtime_error("Cannot read test model PLY");
    while (std::getline(in, line)) {
        if (line == "format ascii 1.0")
            ascii = true;
        std::istringstream row(line);
        std::string a, b;
        size_t n = 0;
        if (row >> a >> b >> n && a == "element") {
            if (b == "vertex")
                vertices = n;
            if (b == "face")
                faces = n;
        }
        if (line == "end_header") {
            header = true;
            break;
        }
    }
    if (!header || !ascii || vertices == 0 || vertices > 1000000 || faces == 0 || faces > 2000000)
        throw std::runtime_error("Unsupported test model header");
    TestModel m;
    m.positions.resize(vertices);
    m.normals.resize(vertices);
    m.faces.reserve(faces);
    Vec3 low{1e8f, 1e8f, 1e8f}, high{-1e8f, -1e8f, -1e8f};
    for (auto &p : m.positions) {
        if (!std::getline(in, line))
            throw std::runtime_error("Truncated PLY vertices");
        std::istringstream row(line);
        if (!(row >> p.x >> p.y >> p.z) || !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            throw std::runtime_error("Invalid PLY vertex");
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    if (high.y - low.y < 1e-6f)
        throw std::runtime_error("Degenerate test model");
    for (size_t i = 0; i < faces; ++i) {
        int n;
        std::array<int, 3> f;
        if (!std::getline(in, line))
            throw std::runtime_error("Truncated PLY faces");
        std::istringstream row(line);
        if (!(row >> n >> f[0] >> f[1] >> f[2]) || n != 3)
            throw std::runtime_error("Only triangle PLY supported");
        for (int index : f)
            if (index < 0 || size_t(index) >= vertices)
                throw std::runtime_error("Invalid PLY index");
        m.faces.push_back(f);
        Vec3 normal = cross(m.positions[f[1]] - m.positions[f[0]], m.positions[f[2]] - m.positions[f[0]]);
        for (int index : f)
            m.normals[index] = m.normals[index] + normal;
    }
    float scale = 3.4f / (high.y - low.y);
    for (size_t i = 0; i < vertices; ++i) {
        auto &p = m.positions[i];
        p = {(p.x - (low.x + high.x) / 2) * scale, (p.y - low.y) * scale + .04f,
             (p.z - (low.z + high.z) / 2) * scale};
        m.normals[i] = normalized(m.normals[i]);
    }
    return m;
}
} // namespace lab
