#include "lix/Render/Framebuffer.hpp"
#include "lix/Core/Log.hpp"

namespace lix {

using namespace gl;

static unsigned int checkStatus() {
    return CheckFramebufferStatus(GL_FRAMEBUFFER);
}

bool Framebuffer::create(int width, int height, Texture2D::Format colorFormat, bool withDepth,
                         int samples) {
    destroy();
    m_width = width;
    m_height = height;
    m_samples = samples;
    m_colorFormat = colorFormat;
    m_hasDepth = withDepth;
    m_depthOnly = false;

    GenFramebuffers(1, &m_fbo);
    bind();
    attachResources(width, height);

    if (checkStatus() != GL_FRAMEBUFFER_COMPLETE) {
        LIX_ERROR("Framebuffer incomplet (%dx%d)", width, height);
        destroy();
        return false;
    }
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

bool Framebuffer::createDepthOnly(int width, int height) {
    destroy();
    m_width = width;
    m_height = height;
    m_samples = 0;
    m_colorFormat = Texture2D::Format::RGBA8;
    m_hasDepth = true;
    m_depthOnly = true;

    GenFramebuffers(1, &m_fbo);
    bind();
    m_depth.createDepth(width, height);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth.id(), 0);
    DrawBuffers(0, nullptr);
    ReadBuffer(GL_NONE);

    if (checkStatus() != GL_FRAMEBUFFER_COMPLETE) {
        LIX_ERROR("Framebuffer d'ombre incomplet");
        destroy();
        return false;
    }
    BindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

void Framebuffer::attachResources(int width, int height) {
    if (m_samples > 0) {
        GenRenderbuffers(1, &m_colorRbo);
        BindRenderbuffer(GL_RENDERBUFFER, m_colorRbo);
        RenderbufferStorageMultisample(GL_RENDERBUFFER, m_samples, GL_RGBA16F, width, height);
        FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_colorRbo);

        if (m_hasDepth) {
            GenRenderbuffers(1, &m_depthRbo);
            BindRenderbuffer(GL_RENDERBUFFER, m_depthRbo);
            RenderbufferStorageMultisample(GL_RENDERBUFFER, m_samples, GL_DEPTH_COMPONENT24,
                                           width, height);
            FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depthRbo);
        }
    } else {
        if (m_depthOnly) {
            // handled in createDepthOnly
            return;
        }
        m_color.createFloat(width, height, m_colorFormat);
        FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color.id(), 0);

        if (m_hasDepth) {
            m_depth.createFloat(width, height, Texture2D::Format::Depth24);
            FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth.id(), 0);
        }
    }
}

void Framebuffer::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    m_width = width;
    m_height = height;
    bind();
    attachResources(width, height);
    BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::destroy() {
    if (m_fbo) { DeleteFramebuffers(1, &m_fbo); m_fbo = 0; }
    if (m_colorRbo) { DeleteRenderbuffers(1, &m_colorRbo); m_colorRbo = 0; }
    if (m_depthRbo) { DeleteRenderbuffers(1, &m_depthRbo); m_depthRbo = 0; }
    m_color.destroy();
    m_depth.destroy();
    m_width = m_height = 0;
}

} // namespace lix
