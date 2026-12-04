#include "lix/Scene/World.hpp"
#include "lix/Core/Log.hpp"

namespace lix {

Entity World::createEntity(const std::string& name) {
    Entity e;
    if (!m_freeIds.empty()) {
        e = m_freeIds.back();
        m_freeIds.pop_back();
    } else {
        e = m_nextId++;
    }
    m_alive[e] = 1;
    m_entities.push_back(e);
    add(e, Name{name});
    add(e, Transform{});
    return e;
}

void World::destroyEntity(Entity e) {
    if (!alive(e)) return;
    destroyScripts();
    m_alive.erase(e);
    for (auto& v : m_entities) {
        if (v == e) { v = m_entities.back(); m_entities.pop_back(); break; }
    }
    m_freeIds.push_back(e);
    remove<Name>(e);
    remove<Transform>(e);
    remove<MeshRenderer>(e);
    remove<LightComponent>(e);
    remove<CameraComponent>(e);
    remove<RigidBody>(e);
    remove<BoxCollider>(e);
    remove<ScriptComponent>(e);
}

void World::startScripts() {
    for (auto& [e, sc] : m_scripts) {
        if (!sc.instance && !sc.scriptName.empty()) {
            sc.instance = scene::ScriptRegistry::get().create(sc.scriptName);
            if (!sc.instance) {
                LIX_WARN("Script inconnu: %s", sc.scriptName.c_str());
            }
        }
        if (sc.instance && !sc.started) {
            sc.instance->onStart(*this, e);
            sc.started = true;
        }
    }
}

void World::updateScripts(float dt) {
    for (auto& [e, sc] : m_scripts) {
        if (sc.instance) sc.instance->onUpdate(*this, e, dt);
    }
}

void World::destroyScripts() {
    for (auto& [e, sc] : m_scripts) {
        if (sc.instance) sc.instance->onDestroy(*this, e);
        sc.instance.reset();
        sc.started = false;
    }
}

void World::clear() {
    destroyScripts();
    m_entities.clear();
    m_freeIds.clear();
    m_alive.clear();
    m_names.clear();
    m_transforms.clear();
    m_meshRenderers.clear();
    m_lights.clear();
    m_cameras.clear();
    m_rigidBodies.clear();
    m_boxColliders.clear();
    m_scripts.clear();
    m_nextId = 1;
    environment = Environment{};
}

glm::vec3 Environment::sunDirection() const {
    // 6h => horizon east, 12h => zenith-ish, 18h => horizon west, night below.
    float theta = (timeOfDay - 6.0f) / 12.0f * 3.14159265f;
    glm::vec3 dir(std::cos(theta), std::sin(theta), 0.25f);
    return glm::normalize(dir);
}

} // namespace lix
