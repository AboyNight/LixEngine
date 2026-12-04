#pragma once

#include "lix/Script/Script.hpp"

#include <vector>

namespace lix {

class PlayerController : public scene::Script {
public:
    void onStart(World& world, Entity self) override;
    void onUpdate(World& world, Entity self, float dt) override;
    void onCollision(World& world, Entity self, Entity other) override;

    float moveSpeed = 6.0f;
    float jumpForce = 8.5f;

    int coins = 0;
    std::vector<Entity> collected;
};

class SpinScript : public scene::Script {
public:
    void onUpdate(World& world, Entity self, float dt) override;
    float speed = 2.5f;
};

} // namespace lix
