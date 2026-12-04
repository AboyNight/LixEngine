#include "lix/Assets/AssetManager.hpp"
#include "lix/Core/Log.hpp"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <direct.h>
#define LIX_GETCWD _getcwd
#else
#include <unistd.h>
#define LIX_GETCWD getcwd
#endif

namespace lix {
namespace meshgen {

std::vector<Vertex> cube(float size) {
    float h = size * 0.5f;
    std::vector<Vertex> v;
    v.reserve(24);
    auto face = [&](const glm::vec3& n, const glm::vec3& u, const glm::vec3& w) {
        for (const glm::vec2& c : {glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(1, 1),
                                   glm::vec2(-1, 1)}) {
            Vertex vertex;
            vertex.position = n * h + u * (c.x * h) + w * (c.y * h);
            vertex.normal = n;
            vertex.uv = glm::vec2((c.x + 1.0f) * 0.5f, (c.y + 1.0f) * 0.5f);
            v.push_back(vertex);
        }
    };
    face(glm::vec3(0, 0, 1), glm::vec3(1, 0, 0), glm::vec3(0, 1, 0));
    face(glm::vec3(0, 0, -1), glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0));
    face(glm::vec3(1, 0, 0), glm::vec3(0, 0, -1), glm::vec3(0, 1, 0));
    face(glm::vec3(-1, 0, 0), glm::vec3(0, 0, 1), glm::vec3(0, 1, 0));
    face(glm::vec3(0, 1, 0), glm::vec3(1, 0, 0), glm::vec3(0, 0, -1));
    face(glm::vec3(0, -1, 0), glm::vec3(1, 0, 0), glm::vec3(0, 0, 1));

    std::vector<unsigned int> indices;
    indices.reserve(36);
    for (unsigned int f = 0; f < 6; ++f) {
        unsigned int o = f * 4;
        unsigned int idx[6] = {o, o + 1, o + 2, o, o + 2, o + 3};
        indices.insert(indices.end(), idx, idx + 6);
    }
    return v;
}

std::vector<unsigned int> cubeIndices() {
    std::vector<unsigned int> indices;
    indices.reserve(36);
    for (unsigned int f = 0; f < 6; ++f) {
        unsigned int o = f * 4;
        unsigned int idx[6] = {o, o + 1, o + 2, o, o + 2, o + 3};
        indices.insert(indices.end(), idx, idx + 6);
    }
    return indices;
}

std::vector<Vertex> uvSphere(float radius, int segments, int rings) {
    std::vector<Vertex> v;
    v.reserve(static_cast<size_t>(segments + 1) * (rings + 1));
    for (int r = 0; r <= rings; ++r) {
        float vr = static_cast<float>(r) / rings;
        float phi = vr * 3.14159265f;
        for (int s = 0; s <= segments; ++s) {
            float us = static_cast<float>(s) / segments;
            float theta = us * 2.0f * 3.14159265f;
            Vertex vertex;
            vertex.normal = glm::vec3(std::sin(phi) * std::cos(theta), std::cos(phi),
                                      std::sin(phi) * std::sin(theta));
            vertex.position = vertex.normal * radius;
            vertex.uv = glm::vec2(us, 1.0f - vr);
            v.push_back(vertex);
        }
    }
    return v;
}

std::vector<unsigned int> uvSphereIndices(int segments, int rings) {
    std::vector<unsigned int> indices;
    indices.reserve(static_cast<size_t>(segments) * rings * 6);
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segments; ++s) {
            unsigned int a = r * (segments + 1) + s;
            unsigned int b = a + segments + 1;
            unsigned int idx[6] = {a, b, a + 1, a + 1, b, b + 1};
            indices.insert(indices.end(), idx, idx + 6);
        }
    }
    return indices;
}

std::vector<Vertex> plane(float size) {
    float h = size * 0.5f;
    std::vector<Vertex> v(4);
    v[0].position = {-h, 0, -h}; v[0].normal = {0, 1, 0}; v[0].uv = {0, 0};
    v[1].position = { h, 0, -h}; v[1].normal = {0, 1, 0}; v[1].uv = {1, 0};
    v[2].position = { h, 0,  h}; v[2].normal = {0, 1, 0}; v[2].uv = {1, 1};
    v[3].position = {-h, 0,  h}; v[3].normal = {0, 1, 0}; v[3].uv = {0, 1};
    return v;
}

std::vector<unsigned int> planeIndices() {
    return {0, 2, 1, 0, 3, 2};
}

std::vector<Vertex> gridPlane(float size, int segments) {
    std::vector<Vertex> v;
    v.reserve(static_cast<size_t>(segments + 1) * (segments + 1));
    float h = size * 0.5f;
    for (int z = 0; z <= segments; ++z) {
        for (int x = 0; x <= segments; ++x) {
            float ux = static_cast<float>(x) / segments;
            float uz = static_cast<float>(z) / segments;
            Vertex vertex;
            vertex.position = {-h + ux * size, 0.0f, -h + uz * size};
            vertex.normal = {0.0f, 1.0f, 0.0f};
            vertex.uv = {ux, uz};
            v.push_back(vertex);
        }
    }
    return v;
}

std::vector<unsigned int> gridPlaneIndices(int segments) {
    std::vector<unsigned int> indices;
    indices.reserve(static_cast<size_t>(segments) * segments * 6);
    for (int z = 0; z < segments; ++z) {
        for (int x = 0; x < segments; ++x) {
            unsigned int a = z * (segments + 1) + x;
            unsigned int b = a + segments + 1;
            unsigned int idx[6] = {a, b, a + 1, a + 1, b, b + 1};
            indices.insert(indices.end(), idx, idx + 6);
        }
    }
    return indices;
}

std::vector<Vertex> quad() {
    std::vector<Vertex> v(4);
    v[0].position = {-0.5f, -0.5f, 0}; v[0].normal = {0, 0, 1}; v[0].uv = {0, 0};
    v[1].position = { 0.5f, -0.5f, 0}; v[1].normal = {0, 0, 1}; v[1].uv = {1, 0};
    v[2].position = { 0.5f,  0.5f, 0}; v[2].normal = {0, 0, 1}; v[2].uv = {1, 1};
    v[3].position = {-0.5f,  0.5f, 0}; v[3].normal = {0, 0, 1}; v[3].uv = {0, 1};
    return v;
}

std::vector<unsigned int> quadIndices() {
    return {0, 1, 2, 0, 2, 3};
}

bool loadOBJ(const std::string& path, std::vector<Vertex>& outVertices,
             std::vector<unsigned int>& outIndices) {
    std::ifstream file(path);
    if (!file) {
        LIX_ERROR("OBJ: fichier introuvable %s", path.c_str());
        return false;
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;
    std::vector<size_t> outPosIndex;
    std::string line;
    outVertices.clear();
    outIndices.clear();
    outPosIndex.clear();

    auto parseIndex = [](const std::string& token, size_t count) -> long {
        long i = std::strtol(token.c_str(), nullptr, 10);
        return i < 0 ? static_cast<long>(count) + i : i - 1;
    };

    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;
        if (tag == "v") {
            glm::vec3 p;
            ss >> p.x >> p.y >> p.z;
            positions.push_back(p);
        } else if (tag == "vn") {
            glm::vec3 n;
            ss >> n.x >> n.y >> n.z;
            normals.push_back(n);
        } else if (tag == "vt") {
            glm::vec2 t;
            ss >> t.x >> t.y;
            uvs.push_back(t);
        } else if (tag == "f") {
            std::vector<unsigned int> face;
            std::string token;
            while (ss >> token) {
                size_t s1 = token.find('/');
                size_t s2 = token.find('/', s1 + 1);
                long pi = parseIndex(token.substr(0, s1), positions.size());
                long ti = -1, ni = -1;
                if (s1 != std::string::npos) {
                    if (s2 != std::string::npos && s2 > s1 + 1) {
                        ti = parseIndex(token.substr(s1 + 1, s2 - s1 - 1), uvs.size());
                    }
                    if (s2 != std::string::npos) {
                        ni = parseIndex(token.substr(s2 + 1), normals.size());
                    }
                }
                Vertex vertex;
                vertex.position = positions[pi];
                vertex.normal = (ni >= 0) ? normals[ni] : glm::vec3(0.0f, 1.0f, 0.0f);
                vertex.uv = (ti >= 0) ? uvs[ti] : glm::vec2(0.0f);
                outVertices.push_back(vertex);
                outPosIndex.push_back(static_cast<size_t>(pi));
                face.push_back(static_cast<unsigned int>(outVertices.size() - 1));
            }
            // Triangulate as a fan (works for convex faces; OBJ importers assume this).
            for (size_t i = 2; i < face.size(); ++i) {
                outIndices.push_back(face[0]);
                outIndices.push_back(face[i - 1]);
                outIndices.push_back(face[i]);
            }
        }
    }

    // Smooth-shade fallback when normals are missing: area-weighted normals per position.
    if (normals.empty()) {
        std::unordered_map<size_t, glm::vec3> accumulated;
        for (size_t i = 0; i + 2 < outIndices.size(); i += 3) {
            glm::vec3 n = glm::cross(outVertices[outIndices[i + 1]].position - outVertices[outIndices[i]].position,
                                     outVertices[outIndices[i + 2]].position - outVertices[outIndices[i]].position);
            for (int k = 0; k < 3; ++k) accumulated[outPosIndex[outIndices[i + k]]] += n;
        }
        for (size_t i = 0; i < outVertices.size(); ++i) {
            auto it = accumulated.find(outPosIndex[i]);
            if (it != accumulated.end()) outVertices[i].normal = glm::normalize(it->second);
        }
    }

    LIX_INFO("OBJ %s charge : %zu sommets, %zu triangles", path.c_str(), outVertices.size(),
             outIndices.size() / 3);
    return !outVertices.empty();
}

} // namespace meshgen

void AssetManager::registerPrimitives() {
    if (!m_meshes.empty()) return;
    registerMesh("cube", meshgen::cube(1.0f), meshgen::cubeIndices());
    registerMesh("sphere", meshgen::uvSphere(0.5f, 48, 24), meshgen::uvSphereIndices(48, 24));
    registerMesh("plane", meshgen::plane(1.0f), meshgen::planeIndices());
    registerMesh("water", meshgen::gridPlane(200.0f, 128), meshgen::gridPlaneIndices(128));
    registerMesh("quad", meshgen::quad(), meshgen::quadIndices());
}

std::shared_ptr<Mesh> AssetManager::loadOBJ(const std::string& name, const std::string& path) {
    auto it = m_meshes.find(name);
    if (it != m_meshes.end()) return it->second;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    if (!meshgen::loadOBJ(path, vertices, indices)) return nullptr;
    registerMesh(name, vertices, indices);
    return m_meshes[name];
}

std::shared_ptr<Mesh> AssetManager::get(const std::string& name) const {
    auto it = m_meshes.find(name);
    return it == m_meshes.end() ? nullptr : it->second;
}

bool AssetManager::registerMesh(const std::string& name, const std::vector<Vertex>& vertices,
                                const std::vector<unsigned int>& indices) {
    auto mesh = std::make_shared<Mesh>();
    if (!mesh->create(vertices, indices)) {
        LIX_ERROR("Echec de creation du mesh '%s'", name.c_str());
        return false;
    }
    m_meshes[name] = std::move(mesh);
    return true;
}

std::string findAssetDir() {
    if (const char* env = std::getenv("LIX_ASSETS")) {
        std::string p = env;
        if (!p.empty() && p.back() != '/') p += '/';
        return p;
    }
    std::string exe;
#ifdef _WIN32
    char buf[MAX_PATH];
    GetModuleFileNameA(nullptr, buf, MAX_PATH);
    exe = buf;
#else
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len > 0) exe.assign(buf, static_cast<size_t>(len));
#endif

    auto contains = [](const std::string& dir) {
        std::ifstream f(dir + "shaders/pbr.frag");
        return f.good();
    };

    // From the executable directory upwards
    std::string dir = exe.substr(0, exe.find_last_of("/\\") + 1);
    for (int i = 0; i < 6; ++i) {
        if (contains(dir + "assets/")) return dir + "assets/";
        if (contains(dir + "../assets/")) return dir + "../assets/";
        std::string parent = dir.substr(0, dir.size() - 1);
        size_t slash = parent.find_last_of("/\\");
        if (slash == std::string::npos) break;
        dir = parent.substr(0, slash + 1);
    }

    // From the working directory upwards
    char cwd[4096];
    if (LIX_GETCWD(cwd, sizeof(cwd))) {
        dir = cwd;
        for (int i = 0; i < 6; ++i) {
            if (contains(dir + "/assets/")) return dir + "/assets/";
            size_t slash = dir.find_last_of("/\\");
            if (slash == std::string::npos) break;
            dir = dir.substr(0, slash);
        }
    }
    return "assets/";
}

} // namespace lix
