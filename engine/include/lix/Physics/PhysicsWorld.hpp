#pragma once

#include "lix/Render/Mesh.hpp"
#include "lix/Scene/World.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace lix {

// Lightweight AABB physics: gravity, integration, resolution against box
// colliders, and collision callbacks for scripts. Not a rigid-body solver:
// perfect for platformers, walkthrough scenes and prototypes.
class PhysicsWorld {
public:
    struct Settings {
        glm::vec3 gravity{0.0f, -18.0f, 0.0f};
        int maxSteps = 3;          // substeps per frame
        float maxDelta = 1.0f / 30.0f;
    };

    Settings settings;

    // Integrates all rigid bodies and resolves collisions.
    void step(World& world, float dt);

    struct Hit {
        Entity other = 0;
        glm::vec3 normal{0.0f};
        float depth = 0.0f;
    };

    // Sweeps an AABB through the world; returns true and fills outHit on block.
    bool castBox(World& world, const AABB& box, const glm::vec3& delta, Hit& outHit) const;

    static AABB worldBox(const Transform& t, const BoxCollider& c);

private:
    struct ColliderRef {
        Entity entity;
        AABB box;
        bool isTrigger;
        bool isStatic;
    };

    std::vector<ColliderRef> collectColliders(World& world, Entity exclude) const;
    void resolve(World& world, Entity e, RigidBody& rb, Transform& tr,
                 const std::vector<ColliderRef>& colliders);
};

} // namespace lix
