#include "lix/Render/Mesh.hpp"
#include "lix/Render/GL.hpp"

namespace lix {

using namespace gl;

Mesh::Mesh(Mesh&& other) noexcept
    : m_vao(other.m_vao), m_vbo(other.m_vbo), m_ebo(other.m_ebo),
      m_indexCount(other.m_indexCount), m_bounds(other.m_bounds) {
    other.m_vao = other.m_vbo = other.m_ebo = 0;
    other.m_indexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        destroy();
        m_vao = other.m_vao;
        m_vbo = other.m_vbo;
        m_ebo = other.m_ebo;
        m_indexCount = other.m_indexCount;
        m_bounds = other.m_bounds;
        other.m_vao = other.m_vbo = other.m_ebo = 0;
        other.m_indexCount = 0;
    }
    return *this;
}

bool Mesh::create(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    destroy();
    if (vertices.empty() || indices.empty()) return false;

    m_bounds = AABB::fromVertices(vertices);
    m_indexCount = static_cast<unsigned int>(indices.size());

    GenVertexArrays(1, &m_vao);
    BindVertexArray(m_vao);

    GenBuffers(1, &m_vbo);
    BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    BufferData(GL_ARRAY_BUFFER, static_cast<long long>(vertices.size() * sizeof(Vertex)),
               vertices.data(), GL_STATIC_DRAW);

    GenBuffers(1, &m_ebo);
    BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<long long>(indices.size() * sizeof(unsigned int)),
               indices.data(), GL_STATIC_DRAW);

    EnableVertexAttribArray(0);
    VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(0));
    EnableVertexAttribArray(1);
    VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(sizeof(float) * 3));
    EnableVertexAttribArray(2);
    VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(sizeof(float) * 6));

    BindVertexArray(0);
    return true;
}

void Mesh::draw() const {
    if (!m_vao) return;
    BindVertexArray(m_vao);
    DrawElements(GL_TRIANGLES, static_cast<int>(m_indexCount), GL_UNSIGNED_INT, nullptr);
}

void Mesh::destroy() {
    if (m_vbo) { DeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_ebo) { DeleteBuffers(1, &m_ebo); m_ebo = 0; }
    if (m_vao) { DeleteVertexArrays(1, &m_vao); m_vao = 0; }
    m_indexCount = 0;
}

} // namespace lix
