#pragma once

#include <glm/glm.hpp>
#include <memory>

namespace lix {

class Texture2D;

struct Material {
    glm::vec4 albedo{1.0f};
    float metallic = 0.0f;
    float roughness = 0.65f;
    glm::vec3 emissive{0.0f};
    float emissiveIntensity = 1.0f;

    std::shared_ptr<Texture2D> albedoMap;
    glm::vec2 tiling{1.0f};

    enum class Type { Opaque, Transparent, Water, Unlit };
    Type type = Type::Opaque;

    // Water-only parameters
    float waveScale = 0.35f;
    float waveSpeed = 1.0f;
    glm::vec3 waterDeep{0.02f, 0.09f, 0.16f};
    glm::vec3 waterShallow{0.05f, 0.35f, 0.45f};

    bool operator==(const Material&) const = default;
};

} // namespace lix
