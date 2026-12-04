#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace lix {

class Texture2D {
public:
    enum class Format { RGBA8, RGBA16F, R8, Depth24, Depth32 };

    Texture2D() = default;
    ~Texture2D() { destroy(); }

    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;

    // From pixel data (RGBA8 expected unless format says otherwise)
    bool create(int width, int height, const unsigned char* pixels, bool generateMipmaps = true,
                bool srgb = false);
    bool createFloat(int width, int height, Format format = Format::RGBA16F);
    bool createDepth(int width, int height);
    bool loadFromFile(const std::string& path, bool srgb = false);

    // Procedural helpers
    bool createChecker(int width, int height, int cells, const glm::vec3& a, const glm::vec3& b);
    bool createNoise(int width, int height, float scale, const glm::vec3& tint);

    void bind(unsigned int unit = 0) const;
    static void unbind(unsigned int unit = 0);

    unsigned int id() const { return m_id; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    bool valid() const { return m_id != 0; }

    void destroy();

    void setFiltering(bool linear, bool mipmaps, bool repeat = true);
    void resize(int width, int height); // for render targets (keeps format)

private:
    unsigned int m_id = 0;
    int m_width = 0;
    int m_height = 0;
    Format m_format = Format::RGBA8;
    bool m_mipmaps = false;
    bool m_srgb = false;
};

} // namespace lix
