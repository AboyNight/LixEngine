#include "lix/Render/Shader.hpp"
#include "lix/Render/GL.hpp"
#include "lix/Core/Log.hpp"

#include <fstream>
#include <sstream>

namespace lix {

using namespace gl;

Shader::~Shader() { release(); }

Shader::Shader(Shader&& other) noexcept
    : m_program(other.m_program), m_uniformCache(std::move(other.m_uniformCache)) {
    other.m_program = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        release();
        m_program = other.m_program;
        m_uniformCache = std::move(other.m_uniformCache);
        other.m_program = 0;
    }
    return *this;
}

void Shader::release() {
    if (m_program) {
        DeleteProgram(m_program);
        m_program = 0;
    }
}

static std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return {};
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    std::string vs = readFile(vertexPath);
    std::string fs = readFile(fragmentPath);
    if (vs.empty() || fs.empty()) {
        LIX_ERROR("Shader: fichier introuvable ou vide (%s, %s)", vertexPath.c_str(), fragmentPath.c_str());
        return false;
    }
    return loadFromSource(vs, fs);
}

bool Shader::loadFromSource(const std::string& vertexSrc, const std::string& fragmentSrc,
                            const std::string& geometrySrc) {
    release();
    unsigned int vs = compileStage(GL_VERTEX_SHADER, vertexSrc, "vertex");
    if (!vs) return false;
    unsigned int fs = compileStage(GL_FRAGMENT_SHADER, fragmentSrc, "fragment");
    if (!fs) { DeleteShader(vs); return false; }
    unsigned int gs = 0;
    if (!geometrySrc.empty()) {
        gs = compileStage(GL_GEOMETRY_SHADER, geometrySrc, "geometry");
        if (!gs) { DeleteShader(vs); DeleteShader(fs); return false; }
    }

    m_program = CreateProgram();
    AttachShader(m_program, vs);
    AttachShader(m_program, fs);
    if (gs) AttachShader(m_program, gs);
    LinkProgram(m_program);
    DeleteShader(vs);
    DeleteShader(fs);
    if (gs) DeleteShader(gs);

    int ok = 0;
    GetProgramiv(m_program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        LIX_ERROR("Shader: erreur de link:\n%s", log);
        release();
        return false;
    }
    return true;
}

unsigned int Shader::compileStage(unsigned int type, const std::string& source, const std::string& name) {
    unsigned int shader = CreateShader(type);
    const char* src = source.c_str();
    ShaderSource(shader, 1, &src, nullptr);
    CompileShader(shader);
    int ok = 0;
    GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        GetShaderInfoLog(shader, sizeof(log), nullptr, log);
        LIX_ERROR("Shader %s: erreur de compilation:\n%s", name.c_str(), log);
        DeleteShader(shader);
        return 0;
    }
    return shader;
}

void Shader::bind() const { UseProgram(m_program); }

int Shader::uniformLocation(const std::string& name) {
    auto it = m_uniformCache.find(name);
    if (it != m_uniformCache.end()) return it->second;
    int loc = GetUniformLocation(m_program, name.c_str());
    m_uniformCache[name] = loc;
    return loc;
}

void Shader::setUniform(const std::string& name, int v) { Uniform1i(uniformLocation(name), v); }
void Shader::setUniform(const std::string& name, float v) { Uniform1f(uniformLocation(name), v); }
void Shader::setUniform(const std::string& name, const glm::vec2& v) { Uniform2f(uniformLocation(name), v.x, v.y); }
void Shader::setUniform(const std::string& name, const glm::vec3& v) { Uniform3f(uniformLocation(name), v.x, v.y, v.z); }
void Shader::setUniform(const std::string& name, const glm::vec4& v) { Uniform4f(uniformLocation(name), v.x, v.y, v.z, v.w); }
void Shader::setUniform(const std::string& name, const glm::mat3& v) { UniformMatrix3fv(uniformLocation(name), 1, GL_FALSE, &v[0][0]); }
void Shader::setUniform(const std::string& name, const glm::mat4& v) { UniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, &v[0][0]); }

} // namespace lix
