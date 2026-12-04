#include "PlayerController.hpp"

#include "lix/Assets/AssetManager.hpp"
#include "lix/Core/Input.hpp"
#include "lix/Core/Log.hpp"
#include "lix/Core/Time.hpp"
#include "lix/Core/Window.hpp"
#include "lix/Physics/PhysicsWorld.hpp"
#include "lix/Render/GL.hpp"
#include "lix/Render/Renderer.hpp"
#include "lix/Render/Shader.hpp"
#include "lix/Scene/Components.hpp"
#include "lix/Scene/World.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace lix;

namespace {

Entity block(World& world, const glm::vec3& pos, const glm::vec3& size, const glm::vec4& color,
             const char* name = "Bloc") {
    Entity e = world.createEntity(name);
    world.getTransform(e)->position = pos;
    world.getTransform(e)->scale = size;
    MeshRenderer& mr = world.addComponent(e, MeshRenderer{});
    mr.meshId = "cube";
    mr.material.albedo = color;
    mr.material.roughness = 0.8f;
    BoxCollider col;
    col.halfExtents = glm::vec3(0.5f);
    world.addComponent(e, col);
    RigidBody rb;
    rb.isStatic = true;
    rb.useGravity = false;
    world.addComponent(e, rb);
    return e;
}

Entity coin(World& world, const glm::vec3& pos) {
    Entity e = world.createEntity("Piece");
    world.getTransform(e)->position = pos;
    world.getTransform(e)->scale = glm::vec3(0.5f, 0.5f, 0.12f);
    MeshRenderer& mr = world.addComponent(e, MeshRenderer{});
    mr.meshId = "cylinder" ;
    if (!AssetManager::get().get("cylinder")) {
        world.getTransform(e)->scale = glm::vec3(0.55f);
        mr.meshId = "sphere";
    }
    mr.material.albedo = glm::vec4(1.0f, 0.82f, 0.15f, 1.0f);
    mr.material.metallic = 1.0f;
    mr.material.roughness = 0.25f;
    mr.material.emissive = glm::vec3(1.0f, 0.7f, 0.1f);
    mr.material.emissiveIntensity = 0.6f;
    mr.castShadows = false;
    BoxCollider col;
    col.halfExtents = glm::vec3(0.5f);
    col.isTrigger = true;
    world.addComponent(e, col);
    ScriptComponent sc;
    sc.scriptName = "Spin";
    world.addComponent(e, sc);
    return e;
}

} // namespace

int main() {
    Window::initGlfw();
    Window window;
    WindowDesc desc;
    desc.title = "LixEngine - Plateformer";
    desc.width = 1280;
    desc.height = 720;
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
    world.name = "Plateformer";
    world.environment.timeOfDay = 15.0f;
    world.environment.timeSpeed = 0.0f;
    world.environment.turbidity = 2.0f;
    world.environment.fogDensity = 0.0008f;

    block(world, glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(40.0f, 1.0f, 12.0f),
          glm::vec4(0.35f, 0.55f, 0.30f, 1.0f), "Sol");

    const float levels[] = {1.0f, 2.5f, 4.0f};
    for (int i = 0; i < 3; ++i) {
        block(world, glm::vec3(-3.0f + i * 5.0f, levels[i], -2.0f),
              glm::vec3(3.0f, 0.4f, 3.0f), glm::vec4(0.65f, 0.45f, 0.30f, 1.0f));
        coin(world, glm::vec3(-3.0f + i * 5.0f, levels[i] + 1.2f, -2.0f));
    }
    block(world, glm::vec3(12.0f, 1.5f, 0.0f), glm::vec3(4.0f, 0.4f, 4.0f),
          glm::vec4(0.55f, 0.60f, 0.65f, 1.0f), "Plateforme");
    coin(world, glm::vec3(12.0f, 2.7f, 0.0f));
    coin(world, glm::vec3(6.0f, 0.8f, 3.5f));
    coin(world, glm::vec3(-6.0f, 0.8f, 3.5f));

    Entity player = world.createEntity("Joueur");
    world.getTransform(player)->position = glm::vec3(0.0f, 1.5f, 3.0f);
    world.getTransform(player)->scale = glm::vec3(0.8f, 1.0f, 0.8f);
    {
        MeshRenderer& mr = world.addComponent(player, MeshRenderer{});
        mr.meshId = "cube";
        mr.material.albedo = glm::vec4(0.95f, 0.35f, 0.25f, 1.0f);
        mr.material.roughness = 0.4f;
        BoxCollider col;
        col.halfExtents = glm::vec3(0.4f, 0.5f, 0.4f);
        world.addComponent(player, col);
        RigidBody rb;
        rb.mass = 1.0f;
        rb.drag = 0.0f;
        world.addComponent(player, rb);
        ScriptComponent sc;
        sc.scriptName = "PlayerController";
        world.addComponent(player, sc);
    }

    world.startScripts();

    PhysicsWorld physics;

    Camera camera;
    camera.fov = 55.0f;
    camera.farPlane = 2000.0f;

    Entity* playerPtr = &player;
    int lastCoins = -1;

    LIX_INFO("Plateformer lance - ZQSD/WASD deplacement, Espace saut, Echap quitter");

    while (!window.shouldClose()) {
        Time::beginFrame();
        Input::newFrame();
        window.pollEvents();

        if (Input::keyPressed(GLFW_KEY_ESCAPE)) window.requestClose();

        world.updateScripts(Time::deltaTime());
        physics.step(world, Time::deltaTime());

        PlayerController* pc = nullptr;
        ScriptComponent* sc = world.getScript(*playerPtr);
        if (sc && sc->instance) pc = static_cast<PlayerController*>(sc->instance.get());

        if (pc && !pc->collected.empty()) {
            for (Entity c : pc->collected) world.destroyEntity(c);
            pc->collected.clear();
        }

        Transform* pt = world.getTransform(*playerPtr);
        if (pt && pt->position.y < -30.0f) {
            pt->position = glm::vec3(0.0f, 1.5f, 3.0f);
            RigidBody* rb = world.getRigidBody(*playerPtr);
            if (rb) rb->velocity = glm::vec3(0.0f);
        }

        if (pc && pc->coins != lastCoins && window.handle()) {
            window.setTitle("LixEngine - Plateformer - Pieces : " + std::to_string(pc->coins) + "/6");
            lastCoins = pc->coins;
        }

        if (pt) {
            glm::vec3 target = pt->position + glm::vec3(0.0f, 5.0f, 9.0f);
            camera.position = glm::mix(camera.position, target, 1.0f - std::exp(-8.0f * Time::deltaTime()));
            camera.yaw = 0.0f;
            camera.pitch = -0.42f;
        }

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

    world.destroyScripts();
    gl::DeleteVertexArrays(1, &emptyVao);
    Input::detach(window.handle());
    Window::shutdownGlfw();
    return 0;
}
