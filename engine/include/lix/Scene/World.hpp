#pragma once

#include "lix/Scene/Components.hpp"
#include "lix/Script/Script.hpp"

#include <glm/glm.hpp>

#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace lix {

// Practical entity-component registry.
// Entities are stable 32-bit ids; components live in per-type hash maps owned
// by the World instance (World is freely copyable, used by editor play/stop).
class World {
public:
    World() = default;

    Entity createEntity(const std::string& name = "Entity");
    void destroyEntity(Entity e);
    bool alive(Entity e) const { return m_alive.count(e) != 0; }
    size_t entityCount() const { return m_alive.size(); }
    const std::vector<Entity>& entities() const { return m_entities; }

    // Component accessors --------------------------------------------------------
    Name&            add(Entity e, Name c = {})            { return m_names[e] = c; }
    Transform&       add(Entity e, Transform c = {})       { return m_transforms[e] = c; }
    MeshRenderer&    add(Entity e, MeshRenderer c = {})    { return m_meshRenderers[e] = c; }
    LightComponent&  add(Entity e, LightComponent c = {})  { return m_lights[e] = c; }
    CameraComponent& add(Entity e, CameraComponent c = {}) { return m_cameras[e] = c; }
    RigidBody&       add(Entity e, RigidBody c = {})       { return m_rigidBodies[e] = c; }
    BoxCollider&     add(Entity e, BoxCollider c = {})     { return m_boxColliders[e] = c; }
    ScriptComponent& add(Entity e, ScriptComponent c = {}) { return m_scripts[e] = c; }

    Name*            getName(Entity e)          { return find(m_names, e); }
    Transform*       getTransform(Entity e)     { return find(m_transforms, e); }
    MeshRenderer*    getMeshRenderer(Entity e)  { return find(m_meshRenderers, e); }
    LightComponent*  getLight(Entity e)         { return find(m_lights, e); }
    CameraComponent* getCamera(Entity e)        { return find(m_cameras, e); }
    RigidBody*       getRigidBody(Entity e)     { return find(m_rigidBodies, e); }
    BoxCollider*     getBoxCollider(Entity e)   { return find(m_boxColliders, e); }
    ScriptComponent* getScript(Entity e)        { return find(m_scripts, e); }

    const Name*            getName(Entity e) const          { return find(m_names, e); }
    const Transform*       getTransform(Entity e) const     { return find(m_transforms, e); }
    const MeshRenderer*    getMeshRenderer(Entity e) const  { return find(m_meshRenderers, e); }
    const LightComponent*  getLight(Entity e) const         { return find(m_lights, e); }
    const CameraComponent* getCamera(Entity e) const        { return find(m_cameras, e); }
    const RigidBody*       getRigidBody(Entity e) const     { return find(m_rigidBodies, e); }
    const BoxCollider*     getBoxCollider(Entity e) const   { return find(m_boxColliders, e); }
    const ScriptComponent* getScript(Entity e) const        { return find(m_scripts, e); }

    template <typename T>
    bool has(Entity e) const {
        return poolConst<T>().count(e) != 0;
    }

    template <typename T>
    void remove(Entity e) {
        pool<T>().erase(e);
    }

    template <typename T>
    T* get(Entity e) {
        return const_cast<T*>(static_cast<const World*>(this)->get<T>(e));
    }

    template <typename T>
    const T* get(Entity e) const {
        return find(poolConst<T>(), e);
    }

    template <typename T>
    T& addComponent(Entity e, T c = T{}) {
        return add(e, c);
    }

    // Pool iteration (editors, systems, renderer)
    auto& names()          { return m_names; }
    auto& transforms()     { return m_transforms; }
    auto& meshRenderers()  { return m_meshRenderers; }
    auto& lights()         { return m_lights; }
    auto& cameras()        { return m_cameras; }
    auto& rigidBodies()    { return m_rigidBodies; }
    auto& boxColliders()   { return m_boxColliders; }
    auto& scripts()        { return m_scripts; }
    const auto& names() const         { return m_names; }
    const auto& transforms() const    { return m_transforms; }
    const auto& meshRenderers() const { return m_meshRenderers; }
    const auto& lights() const        { return m_lights; }
    const auto& cameras() const       { return m_cameras; }
    const auto& rigidBodies() const   { return m_rigidBodies; }
    const auto& boxColliders() const  { return m_boxColliders; }
    const auto& scripts() const       { return m_scripts; }

    // Scripts / systems helpers -------------------------------------------------
    void startScripts();
    void updateScripts(float dt);
    void destroyScripts();

    const Name* nameOf(Entity e) const { return getName(e); }

    // Environment ----------------------------------------------------------------
    Environment environment;
    std::string name = "Sans titre";

    void clear();

private:
    template <typename T>
    static T* find(std::unordered_map<Entity, T>& m, Entity e) {
        auto it = m.find(e);
        return it == m.end() ? nullptr : &it->second;
    }
    template <typename T>
    static const T* find(const std::unordered_map<Entity, T>& m, Entity e) {
        auto it = m.find(e);
        return it == m.end() ? nullptr : &it->second;
    }

    template <typename T>
    auto& pool() {
        if constexpr (std::is_same_v<T, Name>) return m_names;
        else if constexpr (std::is_same_v<T, Transform>) return m_transforms;
        else if constexpr (std::is_same_v<T, MeshRenderer>) return m_meshRenderers;
        else if constexpr (std::is_same_v<T, LightComponent>) return m_lights;
        else if constexpr (std::is_same_v<T, CameraComponent>) return m_cameras;
        else if constexpr (std::is_same_v<T, RigidBody>) return m_rigidBodies;
        else if constexpr (std::is_same_v<T, BoxCollider>) return m_boxColliders;
        else return m_scripts;
    }

    template <typename T>
    const auto& poolConst() const {
        if constexpr (std::is_same_v<T, Name>) return m_names;
        else if constexpr (std::is_same_v<T, Transform>) return m_transforms;
        else if constexpr (std::is_same_v<T, MeshRenderer>) return m_meshRenderers;
        else if constexpr (std::is_same_v<T, LightComponent>) return m_lights;
        else if constexpr (std::is_same_v<T, CameraComponent>) return m_cameras;
        else if constexpr (std::is_same_v<T, RigidBody>) return m_rigidBodies;
        else if constexpr (std::is_same_v<T, BoxCollider>) return m_boxColliders;
        else return m_scripts;
    }

    Entity m_nextId = 1;
    std::vector<Entity> m_entities;
    std::vector<Entity> m_freeIds;
    std::unordered_map<Entity, char> m_alive;

    std::unordered_map<Entity, Name> m_names;
    std::unordered_map<Entity, Transform> m_transforms;
    std::unordered_map<Entity, MeshRenderer> m_meshRenderers;
    std::unordered_map<Entity, LightComponent> m_lights;
    std::unordered_map<Entity, CameraComponent> m_cameras;
    std::unordered_map<Entity, RigidBody> m_rigidBodies;
    std::unordered_map<Entity, BoxCollider> m_boxColliders;
    std::unordered_map<Entity, ScriptComponent> m_scripts;
};

} // namespace lix
