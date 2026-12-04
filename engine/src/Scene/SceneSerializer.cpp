#include "lix/Scene/SceneSerializer.hpp"
#include "lix/Core/Log.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>

namespace lix {

using nlohmann::json;

static json materialToJson(const Material& m) {
    json j;
    j["albedo"] = {m.albedo.r, m.albedo.g, m.albedo.b, m.albedo.a};
    j["metallic"] = m.metallic;
    j["roughness"] = m.roughness;
    j["emissive"] = {m.emissive.r, m.emissive.g, m.emissive.b};
    j["emissiveIntensity"] = m.emissiveIntensity;
    j["tiling"] = {m.tiling.x, m.tiling.y};
    j["type"] = static_cast<int>(m.type);
    j["waveScale"] = m.waveScale;
    j["waveSpeed"] = m.waveSpeed;
    j["waterDeep"] = {m.waterDeep.r, m.waterDeep.g, m.waterDeep.b};
    j["waterShallow"] = {m.waterShallow.r, m.waterShallow.g, m.waterShallow.b};
    return j;
}

static float arr(const json& j, size_t i, float def) {
    return j.is_array() && i < j.size() ? j[i].get<float>() : def;
}

static Material materialFromJson(const json& j) {
    Material m;
    if (j.contains("albedo")) {
        auto a = j["albedo"];
        m.albedo = {arr(a, 0, 1.0f), arr(a, 1, 1.0f), arr(a, 2, 1.0f), arr(a, 3, 1.0f)};
    }
    m.metallic = j.value("metallic", 0.0f);
    m.roughness = j.value("roughness", 0.65f);
    if (j.contains("emissive")) {
        auto e = j["emissive"];
        m.emissive = {arr(e, 0, 0.0f), arr(e, 1, 0.0f), arr(e, 2, 0.0f)};
    }
    m.emissiveIntensity = j.value("emissiveIntensity", 1.0f);
    if (j.contains("tiling")) {
        m.tiling = {arr(j["tiling"], 0, 1.0f), arr(j["tiling"], 1, 1.0f)};
    }
    m.type = static_cast<Material::Type>(j.value("type", 0));
    m.waveScale = j.value("waveScale", 0.35f);
    m.waveSpeed = j.value("waveSpeed", 1.0f);
    if (j.contains("waterDeep")) {
        auto e = j["waterDeep"];
        m.waterDeep = {arr(e, 0, 0.02f), arr(e, 1, 0.09f), arr(e, 2, 0.16f)};
    }
    if (j.contains("waterShallow")) {
        auto e = j["waterShallow"];
        m.waterShallow = {arr(e, 0, 0.05f), arr(e, 1, 0.35f), arr(e, 2, 0.45f)};
    }
    return m;
}

static json vec3ToJson(const glm::vec3& v) { return {v.x, v.y, v.z}; }

static glm::vec3 vec3FromJson(const json& j, glm::vec3 def = {}) {
    return {arr(j, 0, def.x), arr(j, 1, def.y), arr(j, 2, def.z)};
}

std::string SceneSerializer::toJson(const World& world) {
    json j;
    j["format"] = "lix-scene";
    j["version"] = 1;
    j["name"] = world.name;

    const Environment& env = world.environment;
    j["environment"] = {
        {"timeOfDay", env.timeOfDay},
        {"timeSpeed", env.timeSpeed},
        {"turbidity", env.turbidity},
        {"sunIntensity", env.sunIntensity},
        {"fogDensity", env.fogDensity},
        {"fogColor", vec3ToJson(env.fogColor)},
        {"bloomStrength", env.bloomStrength},
        {"bloomThreshold", env.bloomThreshold},
        {"exposure", env.exposure},
        {"waterLevel", env.waterLevel},
    };

    json entities = json::array();
    for (Entity e : world.entities()) {
        json ej;
        ej["id"] = e;
        if (const Name* n = world.getName(e)) ej["name"] = n->name;
        if (const Transform* t = world.getTransform(e)) {
            ej["transform"] = {{"position", vec3ToJson(t->position)},
                               {"rotation", vec3ToJson(t->rotation)},
                               {"scale", vec3ToJson(t->scale)}};
        }
        if (const MeshRenderer* mr = world.getMeshRenderer(e)) {
            ej["mesh"] = {{"meshId", mr->meshId},
                          {"material", materialToJson(mr->material)},
                          {"castShadows", mr->castShadows},
                          {"receiveShadows", mr->receiveShadows},
                          {"visible", mr->visible}};
        }
        if (const LightComponent* l = world.getLight(e)) {
            ej["light"] = {{"type", static_cast<int>(l->type)},
                           {"color", vec3ToJson(l->color)},
                           {"intensity", l->intensity},
                           {"range", l->range},
                           {"innerAngle", l->innerAngle},
                           {"outerAngle", l->outerAngle},
                           {"castShadows", l->castShadows}};
        }
        if (const CameraComponent* c = world.getCamera(e)) {
            ej["camera"] = {{"fov", c->fov},
                            {"nearPlane", c->nearPlane},
                            {"farPlane", c->farPlane},
                            {"active", c->active}};
        }
        if (const RigidBody* rb = world.getRigidBody(e)) {
            ej["rigidBody"] = {{"velocity", vec3ToJson(rb->velocity)},
                               {"useGravity", rb->useGravity},
                               {"isStatic", rb->isStatic},
                               {"mass", rb->mass},
                               {"bounciness", rb->bounciness},
                               {"drag", rb->drag}};
        }
        if (const BoxCollider* bc = world.getBoxCollider(e)) {
            ej["boxCollider"] = {{"halfExtents", vec3ToJson(bc->halfExtents)},
                                 {"isTrigger", bc->isTrigger}};
        }
        if (const ScriptComponent* sc = world.getScript(e)) {
            ej["script"] = {{"scriptName", sc->scriptName}};
        }
        entities.push_back(ej);
    }
    j["entities"] = entities;
    return j.dump(2);
}

bool SceneSerializer::fromJson(World& world, const std::string& text) {
    json j;
    try {
        j = json::parse(text);
    } catch (const std::exception& e) {
        LIX_ERROR("Scene JSON invalide: %s", e.what());
        return false;
    }
    if (j.value("format", "") != "lix-scene") {
        LIX_ERROR("Format de scene inconnu");
        return false;
    }

    world.clear();
    world.name = j.value("name", std::string("Sans titre"));

    if (j.contains("environment")) {
        const json& e = j["environment"];
        Environment& env = world.environment;
        env.timeOfDay = e.value("timeOfDay", env.timeOfDay);
        env.timeSpeed = e.value("timeSpeed", env.timeSpeed);
        env.turbidity = e.value("turbidity", env.turbidity);
        env.sunIntensity = e.value("sunIntensity", env.sunIntensity);
        env.fogDensity = e.value("fogDensity", env.fogDensity);
        if (e.contains("fogColor")) env.fogColor = vec3FromJson(e["fogColor"], env.fogColor);
        env.bloomStrength = e.value("bloomStrength", env.bloomStrength);
        env.bloomThreshold = e.value("bloomThreshold", env.bloomThreshold);
        env.exposure = e.value("exposure", env.exposure);
        env.waterLevel = e.value("waterLevel", env.waterLevel);
    }

    if (!j.contains("entities")) return true;
    for (const auto& ej : j["entities"]) {
        Entity e = world.createEntity(ej.value("name", std::string("Entity")));
        if (ej.contains("transform")) {
            const json& t = ej["transform"];
            Transform tr;
            if (t.contains("position")) tr.position = vec3FromJson(t["position"]);
            if (t.contains("rotation")) tr.rotation = vec3FromJson(t["rotation"]);
            if (t.contains("scale")) tr.scale = vec3FromJson(t["scale"], {1, 1, 1});
            world.add(e, tr);
        }
        if (ej.contains("mesh")) {
            const json& m = ej["mesh"];
            MeshRenderer mr;
            mr.meshId = m.value("meshId", std::string());
            if (m.contains("material")) mr.material = materialFromJson(m["material"]);
            mr.castShadows = m.value("castShadows", true);
            mr.receiveShadows = m.value("receiveShadows", true);
            mr.visible = m.value("visible", true);
            world.add(e, mr);
        }
        if (ej.contains("light")) {
            const json& l = ej["light"];
            LightComponent lc;
            lc.type = static_cast<LightComponent::Type>(l.value("type", 1));
            if (l.contains("color")) lc.color = vec3FromJson(l["color"], {1, 1, 1});
            lc.intensity = l.value("intensity", 1.0f);
            lc.range = l.value("range", 25.0f);
            lc.innerAngle = l.value("innerAngle", 25.0f);
            lc.outerAngle = l.value("outerAngle", 40.0f);
            lc.castShadows = l.value("castShadows", false);
            world.add(e, lc);
        }
        if (ej.contains("camera")) {
            const json& c = ej["camera"];
            CameraComponent cc;
            cc.fov = c.value("fov", 60.0f);
            cc.nearPlane = c.value("nearPlane", 0.1f);
            cc.farPlane = c.value("farPlane", 2000.0f);
            cc.active = c.value("active", false);
            world.add(e, cc);
        }
        if (ej.contains("rigidBody")) {
            const json& r = ej["rigidBody"];
            RigidBody rb;
            if (r.contains("velocity")) rb.velocity = vec3FromJson(r["velocity"]);
            rb.useGravity = r.value("useGravity", true);
            rb.isStatic = r.value("isStatic", false);
            rb.mass = r.value("mass", 1.0f);
            rb.bounciness = r.value("bounciness", 0.0f);
            rb.drag = r.value("drag", 0.0f);
            world.add(e, rb);
        }
        if (ej.contains("boxCollider")) {
            const json& b = ej["boxCollider"];
            BoxCollider bc;
            if (b.contains("halfExtents"))
                bc.halfExtents = vec3FromJson(b["halfExtents"], {0.5f, 0.5f, 0.5f});
            bc.isTrigger = b.value("isTrigger", false);
            world.add(e, bc);
        }
        if (ej.contains("script")) {
            ScriptComponent sc;
            sc.scriptName = ej["script"].value("scriptName", std::string());
            world.add(e, sc);
        }
    }
    return true;
}

bool SceneSerializer::saveToFile(const World& world, const std::string& path) {
    std::ofstream f(path);
    if (!f) {
        LIX_ERROR("Impossible d'ecrire la scene: %s", path.c_str());
        return false;
    }
    f << toJson(world);
    LIX_INFO("Scene sauvegardee: %s", path.c_str());
    return true;
}

bool SceneSerializer::loadFromFile(World& world, const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        LIX_ERROR("Impossible de lire la scene: %s", path.c_str());
        return false;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    return fromJson(world, ss.str());
}

} // namespace lix
