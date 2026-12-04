#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/euler_angles.hpp>

#include <memory>
#include <string>

#include "lix/Render/Material.hpp"

namespace lix {

class Camera;

namespace scene { class Script; }

struct Name {
    std::string name = "Entity";
};

struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; // euler radians
    glm::vec3 scale{1.0f};

    glm::mat4 matrix() const {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m *= glm::eulerAngleYXZ(rotation.y, rotation.x, rotation.z);
        m = glm::scale(m, scale);
        return m;
    }

    glm::vec3 forward() const {
        return glm::normalize(glm::vec3(matrix() * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
    }
    glm::vec3 right() const {
        return glm::normalize(glm::vec3(matrix() * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)));
    }
    glm::vec3 up() const {
        return glm::normalize(glm::vec3(matrix() * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)));
    }
};

struct MeshRenderer {
    std::string meshId;             // registered mesh name (primitives or loaded models)
    Material material;
    bool castShadows = true;
    bool receiveShadows = true;
    bool visible = true;
};

struct LightComponent {
    enum class Type { Directional, Point, Spot };
    Type type = Type::Point;
    glm::vec3 color{1.0f};
    float intensity = 10.0f;
    float range = 25.0f;            // point/spot lights
    float innerAngle = 25.0f;       // spot, degrees
    float outerAngle = 40.0f;       // spot, degrees (direction = forward of the entity)
    bool castShadows = false;       // directional only (single main shadow caster)
};

struct CameraComponent {
    float fov = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 2000.0f;
    bool active = false;
};

struct RigidBody {
    glm::vec3 velocity{0.0f};
    bool useGravity = true;
    bool isStatic = false;
    float mass = 1.0f;
    float bounciness = 0.0f;
    float drag = 0.0f;
    bool grounded = false;
};

struct BoxCollider {
    glm::vec3 halfExtents{0.5f};
    bool isTrigger = false;
};

struct ScriptComponent {
    std::string scriptName;
    std::shared_ptr<scene::Script> instance;
    bool started = false;
};

// Global scene environment (sun, sky, fog, post-processing).
struct Environment {
    float timeOfDay = 10.0f;        // hours [0, 24)
    float timeSpeed = 0.0f;         // hours per second (0 = frozen)
    float turbidity = 2.5f;         // sky haziness
    float sunIntensity = 1.0f;
    float fogDensity = 0.0006f;
    glm::vec3 fogColor{0.55f, 0.65f, 0.8f};
    float bloomStrength = 0.04f;
    float bloomThreshold = 1.0f;
    float exposure = 1.0f;
    float waterLevel = -1000.0f;    // below any scene by default (no water)

    glm::vec3 sunDirection() const; // normalized direction TOWARDS the sun
};

} // namespace lix
