#include "lix/Physics/PhysicsWorld.hpp"

#include <algorithm>
#include <cmath>

namespace lix {

AABB PhysicsWorld::worldBox(const Transform& t, const BoxCollider& c) {
    glm::vec3 he = c.halfExtents * t.scale;
    // Rotation ignored for AABBs (documented limitation): colliders stay axis-aligned.
    AABB box;
    box.min = t.position - he;
    box.max = t.position + he;
    return box;
}

std::vector<PhysicsWorld::ColliderRef> PhysicsWorld::collectColliders(World& world,
                                                                      Entity exclude) const {
    std::vector<ColliderRef> out;
    out.reserve(world.boxColliders().size());
    for (auto& [e, c] : world.boxColliders()) {
        if (e == exclude) continue;
        auto* t = world.getTransform(e);
        if (!t) continue;
        const RigidBody* rb = world.getRigidBody(e);
        ColliderRef ref;
        ref.entity = e;
        ref.box = worldBox(*t, c);
        ref.isTrigger = c.isTrigger;
        ref.isStatic = !rb || rb->isStatic;
        out.push_back(ref);
    }
    return out;
}

void PhysicsWorld::step(World& world, float dt) {
    float remaining = dt;
    for (int i = 0; i < settings.maxSteps && remaining > 0.0f; ++i) {
        float h = std::min(remaining, settings.maxDelta);
        remaining -= h;
        auto colliders = collectColliders(world, 0);
        for (auto& [e, rb] : world.rigidBodies()) {
            auto* t = world.getTransform(e);
            if (!t || rb.isStatic) continue;
            if (rb.useGravity) rb.velocity += settings.gravity * h;
            if (rb.drag > 0.0f) {
                rb.velocity *= std::max(0.0f, 1.0f - rb.drag * h);
            }
            t->position += rb.velocity * h;
            rb.grounded = false;
            resolve(world, e, rb, *t, colliders);
        }
    }
}

void PhysicsWorld::resolve(World& world, Entity e, RigidBody& rb, Transform& tr,
                           const std::vector<ColliderRef>& colliders) {
    const BoxCollider* selfBox = world.getBoxCollider(e);
    if (!selfBox) return;
    AABB self = worldBox(tr, *selfBox);

    for (const ColliderRef& c : colliders) {
        if (c.entity == e) continue;
        glm::vec3 overlapMin = (glm::max)(self.min, c.box.min);
        glm::vec3 overlapMax = (glm::min)(self.max, c.box.max);
        glm::vec3 overlap = overlapMax - overlapMin;
        if (overlap.x <= 0.0f || overlap.y <= 0.0f || overlap.z <= 0.0f) continue;

        if (c.isTrigger) {
            auto* sc = world.getScript(e);
            if (sc && sc->instance) sc->instance->onCollision(world, e, c.entity);
            continue;
        }

        // Minimal translation axis
        float depths[3] = {overlap.x, overlap.y, overlap.z};
        int axis = 0;
        for (int a = 1; a < 3; ++a) {
            if (depths[a] < depths[axis]) axis = a;
        }

        float sign = (self.center()[axis] < c.box.center()[axis]) ? -1.0f : 1.0f;
        tr.position[axis] += depths[axis] * sign;

        if (axis == 1) {
            if (sign > 0.0f) {
                rb.grounded = true;
                if (rb.velocity.y < 0.0f) {
                    rb.velocity.y = -rb.velocity.y * rb.bounciness;
                    if (rb.velocity.y < 0.5f) rb.velocity.y = 0.0f;
                }
            } else if (rb.velocity.y > 0.0f) {
                rb.velocity.y = -rb.velocity.y * rb.bounciness;
            }
        } else {
            float v = rb.velocity[axis];
            rb.velocity[axis] = -v * rb.bounciness;
        }

        auto* sc = world.getScript(e);
        if (sc && sc->instance) sc->instance->onCollision(world, e, c.entity);

        self = worldBox(tr, *selfBox);
    }
}

bool PhysicsWorld::castBox(World& world, const AABB& box, const glm::vec3& delta,
                           Hit& outHit) const {
    auto colliders = collectColliders(world, 0);
    float bestT = 1.0f;
    bool found = false;
    AABB swept = box;
    swept.expand(box.min + delta);
    swept.expand(box.max + delta);

    for (const ColliderRef& c : colliders) {
        if (c.isTrigger) continue;
        glm::vec3 overlapMin = (glm::max)(swept.min, c.box.min);
        glm::vec3 overlapMax = (glm::min)(swept.max, c.box.max);
        glm::vec3 overlap = overlapMax - overlapMin;
        if (overlap.x < 0.0f || overlap.y < 0.0f || overlap.z < 0.0f) continue;
        // Entry time per axis
        float t = 1.0f;
        bool blocks = true;
        for (int a = 0; a < 3; ++a) {
            if (std::abs(delta[a]) < 1e-6f) {
                if (box.max[a] <= c.box.min[a] || box.min[a] >= c.box.max[a]) {
                    blocks = false;
                    break;
                }
            } else {
                float tEnter = (delta[a] > 0.0f ? c.box.min[a] - box.max[a]
                                                : c.box.max[a] - box.min[a]) /
                               delta[a];
                t = std::min(t, std::max(tEnter, 0.0f));
            }
        }
        if (blocks && t <= bestT) {
            bestT = t;
            found = true;
            outHit.other = c.entity;
            outHit.depth = glm::length(delta) * (1.0f - t);
            glm::vec3 rel = (c.box.center() - box.center());
            int axis = 0;
            for (int a = 1; a < 3; ++a) {
                if (std::abs(rel[a]) > std::abs(rel[axis])) axis = a;
            }
            outHit.normal = glm::vec3(0.0f);
            outHit.normal[axis] = rel[axis] > 0.0f ? -1.0f : 1.0f;
        }
    }
    return found;
}

} // namespace lix
