#pragma once

#include "lix/Render/GL.hpp"
#include "lix/Render/Texture.hpp"

namespace lix {

// Simple OpenGL framebuffer wrapper for offscreen rendering.
class Framebuffer {
public:
    Framebuffer() = default;
    ~Framebuffer() { destroy(); }

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    // Color texture + depth texture (both sampled later)
    bool create(int width, int height, Texture2D::Format colorFormat = Texture2D::Format::RGBA8,
                bool withDepth = true, int samples = 0);
    // Depth-only (shadow maps)
    bool createDepthOnly(int width, int height);

    void bind() const { gl::BindFramebuffer(GL_FRAMEBUFFER, m_fbo); }
    static void bindDefault() { gl::BindFramebuffer(GL_FRAMEBUFFER, 0); }

    void resize(int width, int height);
    void destroy();

    unsigned int id() const { return m_fbo; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    int samples() const { return m_samples; }
    Texture2D& colorTexture() { return m_color; }
    Texture2D& depthTexture() { return m_depth; }
    unsigned int colorId() const { return m_color.id(); }
    unsigned int depthId() const { return m_depth.id(); }

private:
    void attachResources(int width, int height);

    unsigned int m_fbo = 0;
    unsigned int m_colorRbo = 0;
    unsigned int m_depthRbo = 0;
    int m_width = 0;
    int m_height = 0;
    int m_samples = 0;
    Texture2D::Format m_colorFormat = Texture2D::Format::RGBA8;
    bool m_hasDepth = true;
    bool m_depthOnly = false;
    Texture2D m_color;
    Texture2D m_depth;
};

} // namespace lix
