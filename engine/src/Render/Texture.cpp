#include "lix/Render/Texture.hpp"
#include "lix/Render/GL.hpp"
#include "lix/Core/Log.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_SIMD
#include <stb_image.h>

#include <cmath>

namespace lix {

using namespace gl;

static unsigned int glFormat(Texture2D::Format f, bool srgb) {
    switch (f) {
        case Texture2D::Format::RGBA8:    return srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
        case Texture2D::Format::RGBA16F:  return GL_RGBA16F;
        case Texture2D::Format::R8:       return GL_R8;
        case Texture2D::Format::Depth24:  return GL_DEPTH_COMPONENT24;
        case Texture2D::Format::Depth32:  return GL_DEPTH_COMPONENT32F;
    }
    return GL_RGBA8;
}

static unsigned int glBaseFormat(Texture2D::Format f) {
    switch (f) {
        case Texture2D::Format::RGBA8:
        case Texture2D::Format::RGBA16F: return GL_RGBA;
        case Texture2D::Format::R8:      return GL_RED;
        case Texture2D::Format::Depth24:
        case Texture2D::Format::Depth32: return GL_DEPTH_COMPONENT;
    }
    return GL_RGBA;
}

static unsigned int glPixelType(Texture2D::Format f) {
    switch (f) {
        case Texture2D::Format::RGBA16F:
        case Texture2D::Format::Depth32: return GL_FLOAT;
        default:              return GL_UNSIGNED_BYTE;
    }
}

bool Texture2D::create(int width, int height, const unsigned char* pixels, bool generateMipmaps,
                       bool srgb) {
    destroy();
    m_width = width;
    m_height = height;
    m_format = Format::RGBA8;
    m_mipmaps = generateMipmaps;
    m_srgb = srgb;

    GenTextures(1, &m_id);
    BindTexture(GL_TEXTURE_2D, m_id);
    PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    TexImage2D(GL_TEXTURE_2D, 0, glFormat(m_format, srgb), width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, pixels);
    setFiltering(true, generateMipmaps, true);
    if (generateMipmaps) GenerateMipmap(GL_TEXTURE_2D);
    return m_id != 0;
}

bool Texture2D::createFloat(int width, int height, Format format) {
    destroy();
    m_width = width;
    m_height = height;
    m_format = format;
    m_mipmaps = false;
    m_srgb = false;

    GenTextures(1, &m_id);
    BindTexture(GL_TEXTURE_2D, m_id);
    TexImage2D(GL_TEXTURE_2D, 0, glFormat(format, false), width, height, 0, glBaseFormat(format),
               glPixelType(format), nullptr);
    setFiltering(true, false, true);
    return m_id != 0;
}

bool Texture2D::createDepth(int width, int height) {
    destroy();
    m_width = width;
    m_height = height;
    m_format = Format::Depth24;
    m_mipmaps = false;
    m_srgb = false;

    GenTextures(1, &m_id);
    BindTexture(GL_TEXTURE_2D, m_id);
    TexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT,
               GL_FLOAT, nullptr);
    // Nearest + clamp-to-edge, required for shadow sampling
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    TexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    return m_id != 0;
}

bool Texture2D::loadFromFile(const std::string& path, bool srgb) {
    int w = 0, h = 0, channels = 0;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!data) {
        LIX_ERROR("Texture: impossible de charger %s (%s)", path.c_str(), stbi_failure_reason());
        return false;
    }
    bool ok = create(w, h, data, true, srgb);
    stbi_image_free(data);
    return ok;
}

bool Texture2D::createChecker(int width, int height, int cells, const glm::vec3& a, const glm::vec3& b) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int cx = (x * cells) / width;
            int cy = (y * cells) / height;
            bool even = ((cx + cy) & 1) == 0;
            const glm::vec3& c = even ? a : b;
            size_t i = (static_cast<size_t>(y) * width + x) * 4;
            pixels[i + 0] = static_cast<unsigned char>(c.r * 255.0f);
            pixels[i + 1] = static_cast<unsigned char>(c.g * 255.0f);
            pixels[i + 2] = static_cast<unsigned char>(c.b * 255.0f);
            pixels[i + 3] = 255;
        }
    }
    return create(width, height, pixels.data(), true, false);
}

bool Texture2D::createNoise(int width, int height, float scale, const glm::vec3& tint) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4);
    auto hash = [](int x, int y) {
        unsigned int h = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(y) * 668265263u;
        h = (h ^ (h >> 13u)) * 1274126177u;
        return ((h ^ (h >> 16u)) & 0xFFFFFFu) / 16777215.0f;
    };
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            float fx = static_cast<float>(x) * scale;
            float fy = static_cast<float>(y) * scale;
            int ix = static_cast<int>(std::floor(fx));
            int iy = static_cast<int>(std::floor(fy));
            float tx = fx - ix, ty = fy - iy;
            tx = tx * tx * (3.0f - 2.0f * tx);
            ty = ty * ty * (3.0f - 2.0f * ty);
            float v00 = hash(ix, iy),     v10 = hash(ix + 1, iy);
            float v01 = hash(ix, iy + 1), v11 = hash(ix + 1, iy + 1);
            float v = (v00 * (1 - tx) + v10 * tx) * (1 - ty) + (v01 * (1 - tx) + v11 * tx) * ty;
            glm::vec3 c = tint * (0.65f + 0.35f * v);
            size_t i = (static_cast<size_t>(y) * width + x) * 4;
            pixels[i + 0] = static_cast<unsigned char>(glm::clamp(c.r, 0.0f, 1.0f) * 255.0f);
            pixels[i + 1] = static_cast<unsigned char>(glm::clamp(c.g, 0.0f, 1.0f) * 255.0f);
            pixels[i + 2] = static_cast<unsigned char>(glm::clamp(c.b, 0.0f, 1.0f) * 255.0f);
            pixels[i + 3] = 255;
        }
    }
    return create(width, height, pixels.data(), true, false);
}

void Texture2D::bind(unsigned int unit) const {
    ActiveTexture(GL_TEXTURE0 + unit);
    BindTexture(GL_TEXTURE_2D, m_id);
}

void Texture2D::unbind(unsigned int unit) {
    ActiveTexture(GL_TEXTURE0 + unit);
    BindTexture(GL_TEXTURE_2D, 0);
}

void Texture2D::setFiltering(bool linear, bool mipmaps, bool repeat) {
    if (!m_id) return;
    BindTexture(GL_TEXTURE_2D, m_id);
    unsigned int minFilter = linear ? (mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR) : GL_NEAREST;
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    unsigned int wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
}

void Texture2D::resize(int width, int height) {
    if (!m_id || (width == m_width && height == m_height)) return;
    m_width = width;
    m_height = height;
    BindTexture(GL_TEXTURE_2D, m_id);
    TexImage2D(GL_TEXTURE_2D, 0, glFormat(m_format, m_srgb), width, height, 0,
               glBaseFormat(m_format), glPixelType(m_format), nullptr);
}

void Texture2D::destroy() {
    if (m_id) {
        DeleteTextures(1, &m_id);
        m_id = 0;
    }
}

} // namespace lix
