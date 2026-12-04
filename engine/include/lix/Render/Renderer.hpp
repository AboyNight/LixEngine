#pragma once

#include "lix/Core/Log.hpp"
#include "lix/Render/Camera.hpp"
#include "lix/Render/Framebuffer.hpp"
#include "lix/Render/Material.hpp"
#include "lix/Render/Shader.hpp"
#include "lix/Scene/World.hpp"

#include <glm/glm.hpp>

namespace lix {

struct RenderStats {
    int drawCalls = 0;
    int triangles = 0;
};

struct RenderSettings {
    bool shadows = true;
    bool bloom = true;
    bool showGrid = false;
    bool wireframe = false;
    int shadowMapSize = 2048;
    int reflectionSize = 512;
};

// Forward HDR renderer: PBR + sky + water + shadows + bloom + tonemapping.
// The final (LDR, tonemapped) image is available through outputTexture() so it
// can be displayed in an editor viewport or blitted to the window.
class Renderer {
public:
    bool init();
    void resize(int width, int height);
    void render(World& world, const Camera& camera, float aspect, float time);

    unsigned int outputTexture() const { return m_outputFbo.colorId(); }
    int width() const { return m_width; }
    int height() const { return m_height; }

    RenderStats stats;
    RenderSettings settings;

private:
    struct SunData {
        glm::vec3 direction{0.0f, 1.0f, 0.0f}; // towards the sun
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        bool valid = false;
    };

    SunData computeSun(const World& world) const;
    void computeAmbient(const SunData& sun, glm::vec3& color, float& intensity) const;

    void drawScene(World& world, const Camera& camera, const glm::mat4& proj, bool forReflection,
                   const glm::mat4& lightSpace, bool shadowsActive, unsigned int reflectionTex,
                   float time, bool renderSky);
    void drawSky(const Camera& camera, const glm::mat4& viewProj, const glm::vec3& sunDir,
                 const World& world, float time);
    void drawFullscreenQuad();

    Shader m_pbr, m_sky, m_water, m_shadow, m_grid;
    Shader m_bright, m_blur, m_composite, m_blit;

    Framebuffer m_sceneFbo;      // MSAA HDR renderbuffers
    Framebuffer m_resolveFbo;    // HDR color texture
    Framebuffer m_outputFbo;     // LDR tonemapped texture (editor/window)
    Framebuffer m_bloomFbo[2];   // half-res HDR ping-pong
    Framebuffer m_shadowFbo;     // depth-only shadow map
    Framebuffer m_reflectFbo;    // HDR reflection for water

    int m_width = 1280;
    int m_height = 720;
    bool m_msaa = true;
};

} // namespace lix
