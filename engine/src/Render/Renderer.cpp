#include "lix/Render/Renderer.hpp"
#include "lix/Assets/AssetManager.hpp"
#include "lix/Render/GL.hpp"

#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>

namespace lix {

using namespace gl;

bool Renderer::init() {
    std::string assets = findAssetDir();

    auto load = [&](Shader& s, const char* vert, const char* frag) {
        if (!s.loadFromFiles(assets + "shaders/" + vert, assets + "shaders/" + frag)) {
            LIX_ERROR("Renderer: echec du chargement du shader %s", vert);
            return false;
        }
        return true;
    };

    bool ok = true;
    ok &= load(m_pbr, "pbr.vert", "pbr.frag");
    ok &= load(m_sky, "fullscreen.vert", "sky.frag");
    ok &= load(m_water, "water.vert", "water.frag");
    ok &= load(m_shadow, "shadow.vert", "shadow.frag");
    ok &= load(m_grid, "pbr.vert", "grid.frag");
    ok &= load(m_bright, "fullscreen.vert", "bright.frag");
    ok &= load(m_blur, "fullscreen.vert", "blur.frag");
    ok &= load(m_composite, "fullscreen.vert", "composite.frag");
    ok &= load(m_blit, "fullscreen.vert", "blit.frag");
    if (!ok) return false;

    m_sceneFbo.create(m_width, m_height, Texture2D::Format::RGBA16F, true, 4);
    if (m_sceneFbo.id() == 0) {
        LIX_WARN("MSAA indisponible, rendu sans anticrenelage");
        m_msaa = false;
        m_sceneFbo.create(m_width, m_height, Texture2D::Format::RGBA16F, true, 0);
    }
    m_resolveFbo.create(m_width, m_height, Texture2D::Format::RGBA16F, true, 0);
    m_outputFbo.create(m_width, m_height, Texture2D::Format::RGBA8, false, 0);
    m_bloomFbo[0].create(m_width / 2, m_height / 2, Texture2D::Format::RGBA16F, false, 0);
    m_bloomFbo[1].create(m_width / 2, m_height / 2, Texture2D::Format::RGBA16F, false, 0);
    m_shadowFbo.createDepthOnly(settings.shadowMapSize, settings.shadowMapSize);
    m_reflectFbo.create(settings.reflectionSize, settings.reflectionSize,
                        Texture2D::Format::RGBA16F, true, 0);

    AssetManager::get().registerPrimitives();
    LIX_INFO("Renderer initialise (%dx%d, MSAA: %s)", m_width, m_height, m_msaa ? "oui" : "non");
    return true;
}

void Renderer::resize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    m_width = width;
    m_height = height;
    m_sceneFbo.resize(width, height);
    m_resolveFbo.resize(width, height);
    m_outputFbo.resize(width, height);
    m_bloomFbo[0].resize(width / 2, height / 2);
    m_bloomFbo[1].resize(width / 2, height / 2);
}

Renderer::SunData Renderer::computeSun(const World& world) const {
    SunData sun;
    sun.direction = world.environment.sunDirection();
    float elev = sun.direction.y;

    float day = std::clamp(elev * 3.0f + 0.05f, 0.0f, 1.0f);
    float dusk = std::clamp(1.0f - std::abs(elev) * 6.0f, 0.0f, 1.0f);

    sun.color = glm::mix(glm::vec3(1.0f, 0.95f, 0.85f), glm::vec3(1.0f, 0.5f, 0.25f), dusk);
    sun.intensity = day * world.environment.sunIntensity * 3.0f;
    sun.valid = true;
    return sun;
}

void Renderer::computeAmbient(const SunData& sun, glm::vec3& color, float& intensity) const {
    float day = std::clamp(sun.direction.y * 3.0f + 0.05f, 0.0f, 1.0f);
    color = glm::mix(glm::vec3(0.05f, 0.07f, 0.12f), glm::vec3(0.55f, 0.7f, 0.9f), day);
    intensity = glm::mix(0.12f, 0.55f, day);
}

void Renderer::render(World& world, const Camera& camera, float aspect, float time) {
    stats.drawCalls = 0;
    stats.triangles = 0;

    SunData sun = computeSun(world);
    glm::vec3 ambientColor;
    float ambientIntensity;
    computeAmbient(sun, ambientColor, ambientIntensity);

    // ------------------------------------------------------------------ shadow
    glm::mat4 lightSpace(1.0f);
    bool shadowsActive = false;
    if (settings.shadows && sun.intensity > 0.01f) {
        glm::vec3 center = camera.position + camera.forward() * 30.0f;
        glm::vec3 lightDir = -sun.direction; // from sun towards scene
        glm::vec3 eye = center - lightDir * 80.0f;
        glm::vec3 up = std::abs(lightDir.y) > 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        glm::mat4 lightView = glm::lookAt(eye, center, up);
        glm::mat4 lightProj = glm::ortho(-45.0f, 45.0f, -45.0f, 45.0f, 1.0f, 200.0f);
        lightSpace = lightProj * lightView;

        m_shadowFbo.bind();
        Viewport(0, 0, settings.shadowMapSize, settings.shadowMapSize);
        ClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        Clear(GL_DEPTH_BUFFER_BIT);
        Enable(GL_DEPTH_TEST);
        DepthMask(GL_TRUE);
        CullFace(GL_FRONT);

        m_shadow.bind();
        UniformMatrix4fv(m_shadow.uniformLocation("uLightSpace"), 1, GL_FALSE, &lightSpace[0][0]);
        for (auto& [e, mr] : world.meshRenderers()) {
            if (!mr.visible || !mr.castShadows) continue;
            auto mesh = AssetManager::get().get(mr.meshId);
            if (!mesh) continue;
            auto* t = world.getTransform(e);
            if (!t) continue;
            UniformMatrix4fv(m_shadow.uniformLocation("uModel"), 1, GL_FALSE, &t->matrix()[0][0]);
            mesh->draw();
            stats.drawCalls++;
        }
        CullFace(GL_BACK);
        shadowsActive = true;
    }

    // -------------------------------------------------------------- reflection
    bool hasWater = world.environment.waterLevel > -999.0f &&
                    !world.meshRenderers().empty();
    unsigned int reflectionTex = 0;
    if (hasWater) {
        float level = world.environment.waterLevel;
        Camera reflCam = camera;
        reflCam.position.y = 2.0f * level - camera.position.y;
        reflCam.pitch = -camera.pitch;
        glm::mat4 reflProj = reflCam.obliqueProjection(aspect, glm::vec4(0, 1, 0, -level));

        m_reflectFbo.bind();
        Viewport(0, 0, settings.reflectionSize, settings.reflectionSize);
        ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        drawScene(world, reflCam, reflProj, true, lightSpace, shadowsActive, 0, time, true);

        reflectionTex = m_reflectFbo.colorId();
    }

    // --------------------------------------------------------------- main pass
    m_sceneFbo.bind();
    Viewport(0, 0, m_width, m_height);
    ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Enable(GL_DEPTH_TEST);
    DepthFunc(GL_LESS);
    DepthMask(GL_TRUE);
    Disable(GL_BLEND);
    if (settings.wireframe) PolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    else PolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glm::mat4 viewProj = camera.projectionMatrix(aspect) * camera.viewMatrix();
    drawScene(world, camera, viewProj, false, lightSpace, shadowsActive, reflectionTex, time,
              true);

    if (settings.wireframe) PolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Resolve MSAA
    if (m_msaa) {
        BindFramebuffer(GL_READ_FRAMEBUFFER, m_sceneFbo.id());
        BindFramebuffer(GL_DRAW_FRAMEBUFFER, m_resolveFbo.id());
        BlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height,
                        GL_COLOR_BUFFER_BIT, GL_NEAREST);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
    } else {
        // sceneFbo color is a renderbuffer-less texture? sceneFbo uses texture when samples=0
        BindFramebuffer(GL_READ_FRAMEBUFFER, m_sceneFbo.id());
        BindFramebuffer(GL_DRAW_FRAMEBUFFER, m_resolveFbo.id());
        BlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height,
                        GL_COLOR_BUFFER_BIT, GL_NEAREST);
        BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // -------------------------------------------------------------------- bloom
    if (settings.bloom) {
        Disable(GL_DEPTH_TEST);
        Enable(GL_BLEND);
        BlendFunc(GL_ONE, GL_ONE);

        m_bright.bind();
        Uniform1f(m_bright.uniformLocation("uThreshold"), world.environment.bloomThreshold);
        m_resolveFbo.bind();
        m_bloomFbo[0].bind();
        Viewport(0, 0, m_bloomFbo[0].width(), m_bloomFbo[0].height());
        m_resolveFbo.colorTexture().bind(0);
        Uniform1i(m_bright.uniformLocation("uScene"), 0);
        drawFullscreenQuad();

        m_blur.bind();
        Uniform1i(m_blur.uniformLocation("uImage"), 0);
        for (int i = 0; i < 2; ++i) {
            // horizontal
            m_bloomFbo[0].bind();
            m_bloomFbo[1].bind();
            m_bloomFbo[0].colorTexture().bind(0);
            Uniform2f(m_blur.uniformLocation("uDirection"), 1.0f / m_bloomFbo[0].width(), 0.0f);
            drawFullscreenQuad();
            // vertical
            m_bloomFbo[1].bind();
            m_bloomFbo[0].bind();
            m_bloomFbo[1].colorTexture().bind(0);
            Uniform2f(m_blur.uniformLocation("uDirection"), 0.0f, 1.0f / m_bloomFbo[0].height());
            drawFullscreenQuad();
        }
        Disable(GL_BLEND);
    }

    // --------------------------------------------------------------- composite
    Disable(GL_DEPTH_TEST);
    m_outputFbo.bind();
    Viewport(0, 0, m_width, m_height);
    ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    Clear(GL_COLOR_BUFFER_BIT);
    m_composite.bind();
    m_resolveFbo.colorTexture().bind(0);
    m_bloomFbo[0].colorTexture().bind(1);
    Uniform1i(m_composite.uniformLocation("uScene"), 0);
    Uniform1i(m_composite.uniformLocation("uBloom"), 1);
    Uniform1f(m_composite.uniformLocation("uExposure"), camera.exposure);
    Uniform1f(m_composite.uniformLocation("uBloomStrength"),
              settings.bloom ? world.environment.bloomStrength : 0.0f);
    drawFullscreenQuad();

    BindFramebuffer(GL_FRAMEBUFFER, 0);
    Enable(GL_DEPTH_TEST);
}

void Renderer::drawSky(const Camera& camera, const glm::mat4& viewProj, const glm::vec3& sunDir,
                       const World& world, float time) {
    DepthMask(GL_FALSE);
    Disable(GL_DEPTH_TEST);
    m_sky.bind();
    Uniform3f(m_sky.uniformLocation("uCameraPos"), camera.position.x, camera.position.y,
              camera.position.z);
    glm::mat4 invViewProj = glm::inverse(viewProj);
    UniformMatrix4fv(m_sky.uniformLocation("uInvViewProj"), 1, GL_FALSE, &invViewProj[0][0]);
    Uniform2f(m_sky.uniformLocation("uResolution"), static_cast<float>(m_width),
              static_cast<float>(m_height));
    Uniform3f(m_sky.uniformLocation("uSunDirection"), sunDir.x, sunDir.y, sunDir.z);
    Uniform1f(m_sky.uniformLocation("uTurbidity"), world.environment.turbidity);
    Uniform1f(m_sky.uniformLocation("uTime"), time);
    drawFullscreenQuad();
    stats.drawCalls++;
    Enable(GL_DEPTH_TEST);
    DepthMask(GL_TRUE);
}

void Renderer::drawScene(World& world, const Camera& camera, const glm::mat4& viewProj,
                         bool forReflection, const glm::mat4& lightSpace, bool shadowsActive,
                         unsigned int reflectionTex, float time, bool renderSky) {
    SunData sun = computeSun(world);
    glm::vec3 ambientColor;
    float ambientIntensity;
    computeAmbient(sun, ambientColor, ambientIntensity);

    const Environment& env = world.environment;

    if (renderSky) drawSky(camera, viewProj, sun.direction, world, time);

    // Point lights
    glm::vec3 plPos[8];
    glm::vec3 plColor[8];
    float plRange[8];
    int plCount = 0;
    for (auto& [e, light] : world.lights()) {
        if (light.type != LightComponent::Type::Point || plCount >= 8) continue;
        auto* t = world.getTransform(e);
        if (!t) continue;
        plPos[plCount] = t->position;
        plColor[plCount] = light.color * light.intensity;
        plRange[plCount] = light.range;
        plCount++;
    }

    glm::vec3 slPos[8];
    glm::vec3 slDir[8];
    glm::vec3 slColor[8];
    float slRange[8];
    float slInner[8];
    float slOuter[8];
    int slCount = 0;
    for (auto& [e, light] : world.lights()) {
        if (light.type != LightComponent::Type::Spot || slCount >= 8) continue;
        auto* t = world.getTransform(e);
        if (!t) continue;
        slPos[slCount] = t->position;
        slDir[slCount] = glm::normalize(t->forward());
        slColor[slCount] = light.color * light.intensity;
        slRange[slCount] = light.range;
        slInner[slCount] = std::cos(glm::radians(std::min(light.innerAngle, light.outerAngle)));
        slOuter[slCount] = std::cos(glm::radians(light.outerAngle));
        slCount++;
    }

    auto setupCommon = [&](Shader& s) {
        UniformMatrix4fv(s.uniformLocation("uViewProj"), 1, GL_FALSE, &viewProj[0][0]);
        UniformMatrix4fv(s.uniformLocation("uLightSpace"), 1, GL_FALSE, &lightSpace[0][0]);
        Uniform3f(s.uniformLocation("uCameraPos"), camera.position.x, camera.position.y,
                  camera.position.z);
        Uniform3f(s.uniformLocation("uSunDirection"), sun.direction.x, sun.direction.y,
                  sun.direction.z);
        Uniform3f(s.uniformLocation("uSunColor"), sun.color.r, sun.color.g, sun.color.b);
        Uniform1f(s.uniformLocation("uSunIntensity"), sun.intensity);
        Uniform1i(s.uniformLocation("uSunShadows"), shadowsActive && !forReflection ? 1 : 0);
        Uniform3f(s.uniformLocation("uAmbientColor"), ambientColor.r, ambientColor.g,
                  ambientColor.b);
        Uniform1f(s.uniformLocation("uAmbientIntensity"), ambientIntensity);
        Uniform1f(s.uniformLocation("uFogDensity"), env.fogDensity);
        Uniform3f(s.uniformLocation("uFogColor"), env.fogColor.r, env.fogColor.g, env.fogColor.b);
    };

    // ------------------------------------------------------------- opaque pass
    m_pbr.bind();
    setupCommon(m_pbr);
    m_shadowFbo.depthTexture().bind(1);
    Uniform1i(m_pbr.uniformLocation("uShadowMap"), 1);
    Uniform1i(m_pbr.uniformLocation("uPointLightCount"), plCount);
    Uniform3fv(m_pbr.uniformLocation("uPointLightPos[0]"), plCount, &plPos[0][0]);
    Uniform3fv(m_pbr.uniformLocation("uPointLightColor[0]"), plCount, &plColor[0][0]);
    Uniform1fv(m_pbr.uniformLocation("uPointLightRange[0]"), plCount, plRange);
    Uniform1i(m_pbr.uniformLocation("uSpotLightCount"), slCount);
    Uniform3fv(m_pbr.uniformLocation("uSpotLightPos[0]"), slCount, &slPos[0][0]);
    Uniform3fv(m_pbr.uniformLocation("uSpotLightDir[0]"), slCount, &slDir[0][0]);
    Uniform3fv(m_pbr.uniformLocation("uSpotLightColor[0]"), slCount, &slColor[0][0]);
    Uniform1fv(m_pbr.uniformLocation("uSpotLightRange[0]"), slCount, slRange);
    Uniform1fv(m_pbr.uniformLocation("uSpotLightInner[0]"), slCount, slInner);
    Uniform1fv(m_pbr.uniformLocation("uSpotLightOuter[0]"), slCount, slOuter);

    std::vector<std::pair<Entity, MeshRenderer*>> transparent;
    for (auto& [e, mr] : world.meshRenderers()) {
        if (!mr.visible) continue;
        if (mr.material.type == Material::Type::Water && forReflection) continue;
        if (mr.material.type == Material::Type::Transparent) {
            transparent.push_back({e, &mr});
            continue;
        }
        if (mr.material.type == Material::Type::Water) continue;
        auto mesh = AssetManager::get().get(mr.meshId);
        auto* t = world.getTransform(e);
        if (!mesh || !t) continue;
        glm::mat4 model = t->matrix();
        UniformMatrix4fv(m_pbr.uniformLocation("uModel"), 1, GL_FALSE, &model[0][0]);
        Uniform3f(m_pbr.uniformLocation("uAlbedo"), mr.material.albedo.r, mr.material.albedo.g,
                  mr.material.albedo.b);
        Uniform1f(m_pbr.uniformLocation("uMetallic"), mr.material.metallic);
        Uniform1f(m_pbr.uniformLocation("uRoughness"), mr.material.roughness);
        Uniform3f(m_pbr.uniformLocation("uEmissive"), mr.material.emissive.r,
                  mr.material.emissive.g, mr.material.emissive.b);
        Uniform1f(m_pbr.uniformLocation("uEmissiveIntensity"), mr.material.emissiveIntensity);
        Uniform2f(m_pbr.uniformLocation("uTiling"), mr.material.tiling.x, mr.material.tiling.y);
        if (mr.material.albedoMap && mr.material.albedoMap->valid()) {
            mr.material.albedoMap->bind(0);
            Uniform1i(m_pbr.uniformLocation("uAlbedoMap"), 0);
            Uniform1i(m_pbr.uniformLocation("uHasAlbedoMap"), 1);
        } else {
            Uniform1i(m_pbr.uniformLocation("uHasAlbedoMap"), 0);
        }
        mesh->draw();
        stats.drawCalls++;
        stats.triangles += static_cast<int>(mesh->indexCount() / 3);
    }

    // ------------------------------------------------------------------ water
    if (!forReflection && env.waterLevel > -999.0f) {
        for (auto& [e, mr] : world.meshRenderers()) {
            if (!mr.visible || mr.material.type != Material::Type::Water) continue;
            auto mesh = AssetManager::get().get(mr.meshId);
            auto* t = world.getTransform(e);
            if (!mesh || !t) continue;
            m_water.bind();
            setupCommon(m_water);
            glm::mat4 model = t->matrix();
            UniformMatrix4fv(m_water.uniformLocation("uModel"), 1, GL_FALSE, &model[0][0]);
            Uniform1f(m_water.uniformLocation("uTime"), time);
            Uniform1f(m_water.uniformLocation("uWaveScale"), mr.material.waveScale);
            Uniform1f(m_water.uniformLocation("uWaveSpeed"), mr.material.waveSpeed);
            Uniform3f(m_water.uniformLocation("uDeepColor"), mr.material.waterDeep.r,
                      mr.material.waterDeep.g, mr.material.waterDeep.b);
            Uniform3f(m_water.uniformLocation("uShallowColor"), mr.material.waterShallow.r,
                      mr.material.waterShallow.g, mr.material.waterShallow.b);
            Uniform2f(m_water.uniformLocation("uResolution"), static_cast<float>(m_width),
                      static_cast<float>(m_height));
            gl::ActiveTexture(GL_TEXTURE2);
            gl::BindTexture(GL_TEXTURE_2D, reflectionTex);
            Uniform1i(m_water.uniformLocation("uReflection"), 2);
            mesh->draw();
            stats.drawCalls++;
            stats.triangles += static_cast<int>(mesh->indexCount() / 3);
        }
    }

    // ------------------------------------------------------------ editor grid
    if (!forReflection && settings.showGrid) {
        Enable(GL_BLEND);
        BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        m_grid.bind();
        UniformMatrix4fv(m_grid.uniformLocation("uViewProj"), 1, GL_FALSE, &viewProj[0][0]);
        UniformMatrix4fv(m_grid.uniformLocation("uLightSpace"), 1, GL_FALSE, &lightSpace[0][0]);
        Uniform3f(m_grid.uniformLocation("uCameraPos"), camera.position.x, camera.position.y,
                  camera.position.z);
        Uniform1f(m_grid.uniformLocation("uGridSize"), 200.0f);
        auto mesh = AssetManager::get().get("water");
        if (mesh) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 0.0f));
            UniformMatrix4fv(m_grid.uniformLocation("uModel"), 1, GL_FALSE, &model[0][0]);
            mesh->draw();
            stats.drawCalls++;
        }
        Disable(GL_BLEND);
    }

    // --------------------------------------------------------- transparent pass
    if (!transparent.empty()) {
        Enable(GL_BLEND);
        BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        DepthMask(GL_FALSE);
        m_pbr.bind();
        setupCommon(m_pbr);
        m_shadowFbo.depthTexture().bind(1);
        Uniform1i(m_pbr.uniformLocation("uShadowMap"), 1);
        Uniform1i(m_pbr.uniformLocation("uPointLightCount"), plCount);
        Uniform3fv(m_pbr.uniformLocation("uPointLightPos[0]"), plCount, &plPos[0][0]);
        Uniform3fv(m_pbr.uniformLocation("uPointLightColor[0]"), plCount, &plColor[0][0]);
        Uniform1fv(m_pbr.uniformLocation("uPointLightRange[0]"), plCount, plRange);
        Uniform1i(m_pbr.uniformLocation("uSpotLightCount"), slCount);
        Uniform3fv(m_pbr.uniformLocation("uSpotLightPos[0]"), slCount, &slPos[0][0]);
        Uniform3fv(m_pbr.uniformLocation("uSpotLightDir[0]"), slCount, &slDir[0][0]);
        Uniform3fv(m_pbr.uniformLocation("uSpotLightColor[0]"), slCount, &slColor[0][0]);
        Uniform1fv(m_pbr.uniformLocation("uSpotLightRange[0]"), slCount, slRange);
        Uniform1fv(m_pbr.uniformLocation("uSpotLightInner[0]"), slCount, slInner);
        Uniform1fv(m_pbr.uniformLocation("uSpotLightOuter[0]"), slCount, slOuter);
        for (auto& [e, mr] : transparent) {
            auto mesh = AssetManager::get().get(mr->meshId);
            auto* t = world.getTransform(e);
            if (!mesh || !t) continue;
            glm::mat4 model = t->matrix();
            UniformMatrix4fv(m_pbr.uniformLocation("uModel"), 1, GL_FALSE, &model[0][0]);
            Uniform4f(m_pbr.uniformLocation("uAlbedo"), mr->material.albedo.r,
                      mr->material.albedo.g, mr->material.albedo.b, mr->material.albedo.a);
            Uniform1f(m_pbr.uniformLocation("uMetallic"), mr->material.metallic);
            Uniform1f(m_pbr.uniformLocation("uRoughness"), mr->material.roughness);
            Uniform3f(m_pbr.uniformLocation("uEmissive"), mr->material.emissive.r,
                      mr->material.emissive.g, mr->material.emissive.b);
            Uniform1f(m_pbr.uniformLocation("uEmissiveIntensity"), mr->material.emissiveIntensity);
            Uniform2f(m_pbr.uniformLocation("uTiling"), mr->material.tiling.x,
                      mr->material.tiling.y);
            if (mr->material.albedoMap && mr->material.albedoMap->valid()) {
                mr->material.albedoMap->bind(0);
                Uniform1i(m_pbr.uniformLocation("uAlbedoMap"), 0);
                Uniform1i(m_pbr.uniformLocation("uHasAlbedoMap"), 1);
            } else {
                Uniform1i(m_pbr.uniformLocation("uHasAlbedoMap"), 0);
            }
            mesh->draw();
            stats.drawCalls++;
            stats.triangles += static_cast<int>(mesh->indexCount() / 3);
        }
        DepthMask(GL_TRUE);
        Disable(GL_BLEND);
    }
}

void Renderer::drawFullscreenQuad() {
    DrawArrays(GL_TRIANGLES, 0, 3);
}

} // namespace lix
