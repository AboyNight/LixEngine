#pragma once

#include "lix/Render/GL.hpp"

#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

namespace lix {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
    bool loadFromSource(const std::string& vertexSrc, const std::string& fragmentSrc,
                        const std::string& geometrySrc = {});

    void bind() const;
    void unbind() const { gl::UseProgram(0); }
    unsigned int id() const { return m_program; }
    int uniformLocation(const std::string& name);

    void setUniform(const std::string& name, int v);
    void setUniform(const std::string& name, float v);
    void setUniform(const std::string& name, const glm::vec2& v);
    void setUniform(const std::string& name, const glm::vec3& v);
    void setUniform(const std::string& name, const glm::vec4& v);
    void setUniform(const std::string& name, const glm::mat3& v);
    void setUniform(const std::string& name, const glm::mat4& v);

private:
    unsigned int compileStage(unsigned int type, const std::string& source, const std::string& name);
    void release();

    unsigned int m_program = 0;
    std::unordered_map<std::string, int> m_uniformCache;
};

} // namespace lix
