#include "lix/Assets/AssetManager.hpp"
#include "lix/Core/Input.hpp"
#include "lix/Core/Log.hpp"
#include "lix/Core/Time.hpp"
#include "lix/Core/Window.hpp"
#include "lix/Render/GL.hpp"
#include "lix/Render/Renderer.hpp"
#include "lix/Render/Shader.hpp"
#include "lix/Scene/Components.hpp"
#include "lix/Scene/World.hpp"

#include <glm/glm.hpp>

#include <cmath>

using namespace lix;

namespace {

struct EntityFactory {
    World& world;

    Entity ground(const glm::vec3& pos, const glm::vec3& size, const glm::vec4& color) {
        Entity e = world.createEntity("Sol");
        world.getTransform(e)->position = pos;
        world.getTransform(e)->scale = size;
        MeshRenderer& mr = world.addComponent(e, MeshRenderer{});
        mr.meshId = "cube";
        mr.material.albedo = color;
        mr.material.roughness = 0.85f;
        BoxCollider col;
        col.halfExtents = glm::vec3(0.5f);
        world.addComponent(e, col);
        RigidBody rb;
        rb.isStatic = true;
        rb.useGravity = false;
        world.addComponent(e, rb);
        return e;
    }

    Entity sphere(const glm::vec3& pos, float radius, const Material& mat) {
        Entity e = world.createEntity("Sphere");
        world.getTransform(e)->position = pos;
        world.getTransform(e)->scale = glm::vec3(radius * 2.0f);
        MeshRenderer& mr = world.addComponent(e, MeshRenderer{});
        mr.meshId = "sphere";
        mr.material = mat;
        return e;
    }
};

} // namespace

int main() {
    Window::initGlfw();
    Window window;
    WindowDesc desc;
    desc.title = "LixEngine - Showcase";
    desc.width = 1600;
    desc.height = 900;
    if (!window.create(desc)) {
        LIX_ERROR("Impossible de creer la fenetre");
        Window::shutdownGlfw();
        return 1;
    }
    window.makeContextCurrent();
    window.setVSync(true);

    if (!gl::Load(reinterpret_cast<void* (*)(const char*)>(glfwGetProcAddress))) {
        LIX_ERROR("Echec du chargement d'OpenGL");
        Window::shutdownGlfw();
        return 1;
    }
    Input::attach(window.handle());

    Renderer renderer;
    if (!renderer.init()) {
        LIX_ERROR("Echec de l'initialisation du renderer");
        Window::shutdownGlfw();
        return 1;
    }
    renderer.resize(window.framebufferWidth(), window.framebufferHeight());
    window.onResize = [&](int w, int h) { renderer.resize(w, h); };

    AssetManager::get().registerPrimitives();

    Shader blit;
    blit.loadFromFiles(findAssetDir() + "/shaders/fullscreen.vert",
                       findAssetDir() + "/shaders/blit.frag");
    unsigned int emptyVao = 0;
    gl::GenVertexArrays(1, &emptyVao);

    World world;
    world.name = "Showcase";
    world.environment.timeOfDay = 9.5f;
    world.environment.timeSpeed = 0.15f;
    world.environment.waterLevel = -0.6f;
    world.environment.fogDensity = 0.0012f;
    world.environment.bloomStrength = 0.05f;
    world.environment.exposure = 1.1f;

    EntityFactory f{world};

    f.ground(glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(60.0f, 1.0f, 60.0f),
             glm::vec4(0.32f, 0.38f, 0.30f, 1.0f));
    f.ground(glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(14.0f, 0.1f, 14.0f),
             glm::vec4(0.55f, 0.53f, 0.50f, 1.0f));

    const glm::vec4 palette[] = {
        glm::vec4(1.00f, 0.25f, 0.15f, 1.0f),
        glm::vec4(0.95f, 0.65f, 0.10f, 1.0f),
        glm::vec4(0.15f, 0.75f, 0.30f, 1.0f),
        glm::vec4(0.15f, 0.45f, 0.95f, 1.0f),
        glm::vec4(0.70f, 0.20f, 0.80f, 1.0f),
        glm::vec4(0.92f, 0.92f, 0.95f, 1.0f),
    };

    for (int i = 0; i < 6; ++i) {
        Material mat;
        mat.albedo = palette[i];
        mat.metallic = (i % 2 == 0) ? 1.0f : 0.0f;
        mat.roughness = 0.08f + 0.18f * static_cast<float>(i);
        float a = static_cast<float>(i) / 6.0f * 6.2831853f;
        f.sphere(glm::vec3(std::cos(a) * 5.0f, 1.2f, std::sin(a) * 5.0f), 0.8f, mat);
    }

    Entity lamp = world.createEntity("Lampe");
    world.getTransform(lamp)->position = glm::vec3(0.0f, 4.0f, 0.0f);
    LightComponent& light = world.addComponent(lamp, LightComponent{});
    light.type = LightComponent::Type::Point;
    light.color = glm::vec3(1.0f, 0.75f, 0.45f);
    light.intensity = 20.0f;
    light.range = 25.0f;
    {
        MeshRenderer& mr = world.addComponent(lamp, MeshRenderer{});
        mr.meshId = "sphere";
        mr.material.type = Material::Type::Unlit;
        mr.material.emissive = light.color;
        mr.material.emissiveIntensity = 2.0f;
        mr.castShadows = false;
        world.getTransform(lamp)->scale = glm::vec3(0.15f);
    }

    Entity sunGizmo = world.createEntity("Soleil");
    world.addComponent(sunGizmo, LightComponent{});

    Camera camera;
    camera.fov = 55.0f;
    camera.farPlane = 3000.0f;
    camera.exposure = 1.1f;

    float orbitAngle = 0.6f;
    float orbitRadius = 16.0f;
    float orbitHeight = 6.5f;

    LIX_INFO("Showcase lance - A/D orbite, W/S hauteur, molette distance, Echap quitter");

    while (!window.shouldClose()) {
        Time::beginFrame();
        Input::newFrame();
        window.pollEvents();

        if (Input::keyPressed(GLFW_KEY_ESCAPE)) window.requestClose();

        if (Input::keyDown(GLFW_KEY_A) || Input::keyDown(GLFW_KEY_LEFT)) orbitAngle -= 0.6f * Time::deltaTime();
        if (Input::keyDown(GLFW_KEY_D) || Input::keyDown(GLFW_KEY_RIGHT)) orbitAngle += 0.6f * Time::deltaTime();
        if (Input::keyDown(GLFW_KEY_W) || Input::keyDown(GLFW_KEY_UP)) orbitHeight += 4.0f * Time::deltaTime();
        if (Input::keyDown(GLFW_KEY_S) || Input::keyDown(GLFW_KEY_DOWN)) orbitHeight -= 4.0f * Time::deltaTime();
        orbitHeight = glm::clamp(orbitHeight, 1.0f, 40.0f);
        orbitRadius += static_cast<float>(Input::scrollDelta().y);
        orbitRadius = glm::clamp(orbitRadius, 5.0f, 45.0f);

        camera.position = glm::vec3(std::cos(orbitAngle) * orbitRadius, orbitHeight,
                                    std::sin(orbitAngle) * orbitRadius);
        camera.yaw = orbitAngle + 3.14159265f * 0.5f;
        camera.pitch = -0.28f;

        world.environment.timeOfDay =
            std::fmod(world.environment.timeOfDay + world.environment.timeSpeed * Time::deltaTime(), 24.0f);

        float aspect = static_cast<float>(window.framebufferWidth()) /
                       std::max(1, window.framebufferHeight());
        renderer.render(world, camera, aspect, Time::elapsed());

        gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
        gl::Viewport(0, 0, window.framebufferWidth(), window.framebufferHeight());
        gl::Disable(GL_DEPTH_TEST);
        blit.bind();
        blit.setUniform("uImage", 0);
        gl::ActiveTexture(GL_TEXTURE0);
        gl::BindTexture(GL_TEXTURE_2D, renderer.outputTexture());
        gl::BindVertexArray(emptyVao);
        gl::DrawArrays(GL_TRIANGLES, 0, 3);
        gl::BindVertexArray(0);
        gl::Enable(GL_DEPTH_TEST);

        window.swapBuffers();
    }

    gl::DeleteVertexArrays(1, &emptyVao);
    Input::detach(window.handle());
    Window::shutdownGlfw();
    return 0;
}
