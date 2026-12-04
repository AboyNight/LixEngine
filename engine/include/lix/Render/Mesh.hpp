#pragma once

#include <glm/glm.hpp>
#include <vector>

namespace lix {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
};

struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    glm::vec3 center() const { return (min + max) * 0.5f; }
    glm::vec3 size() const { return max - min; }
    void expand(const glm::vec3& p) {
        min = (glm::min)(min, p);
        max = (glm::max)(max, p);
    }
    static AABB fromVertices(const std::vector<Vertex>& verts) {
        AABB box;
        box.min = glm::vec3(1e9f);
        box.max = glm::vec3(-1e9f);
        for (const auto& v : verts) box.expand(v.position);
        return box;
    }
};

class Mesh {
public:
    Mesh() = default;
    ~Mesh() { destroy(); }

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    bool create(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void draw() const;
    void destroy();

    bool valid() const { return m_vao != 0; }
    unsigned int indexCount() const { return m_indexCount; }
    const AABB& bounds() const { return m_bounds; }

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    unsigned int m_indexCount = 0;
    AABB m_bounds;
};

} // namespace lix
