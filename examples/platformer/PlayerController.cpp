#include "PlayerController.hpp"

#include "lix/Core/Input.hpp"
#include "lix/Core/Log.hpp"
#include "lix/Scene/Components.hpp"
#include "lix/Scene/World.hpp"

namespace lix {

void PlayerController::onStart(World& world, Entity self) {
    (void)world;
    (void)self;
    LIX_INFO("PlayerController demarre");
}

void PlayerController::onUpdate(World& world, Entity self, float dt) {
    RigidBody* rb = world.getRigidBody(self);
    if (!rb) return;

    glm::vec3 move{0.0f};
    if (Input::keyDown(GLFW_KEY_A) || Input::keyDown(GLFW_KEY_Q) || Input::keyDown(GLFW_KEY_LEFT))
        move.x -= 1.0f;
    if (Input::keyDown(GLFW_KEY_D) || Input::keyDown(GLFW_KEY_RIGHT))
        move.x += 1.0f;
    if (Input::keyDown(GLFW_KEY_W) || Input::keyDown(GLFW_KEY_Z) || Input::keyDown(GLFW_KEY_UP))
        move.z -= 1.0f;
    if (Input::keyDown(GLFW_KEY_S) || Input::keyDown(GLFW_KEY_DOWN))
        move.z += 1.0f;

    rb->velocity.x = move.x * moveSpeed;
    rb->velocity.z = move.z * moveSpeed;

    if ((Input::keyPressed(GLFW_KEY_SPACE) || Input::keyPressed(GLFW_KEY_W)) && rb->grounded) {
        rb->velocity.y = jumpForce;
        rb->grounded = false;
    }
}

void PlayerController::onCollision(World& world, Entity self, Entity other) {
    const Name* n = world.getName(other);
    if (!n) return;
    if (n->name.rfind("Piece", 0) == 0) {
        collected.push_back(other);
        coins++;
    }
}

void SpinScript::onUpdate(World& world, Entity self, float dt) {
    Transform* t = world.getTransform(self);
    if (!t) return;
    t->rotation.y += speed * dt;
    t->rotation.x += speed * 0.6f * dt;
}

} // namespace lix

LIX_REGISTER_SCRIPT("PlayerController", PlayerController)
LIX_REGISTER_SCRIPT("Spin", SpinScript)
