#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace lix {

class Camera {
public:
    // Perspective parameters
    float fov = 60.0f;           // degrees, vertical
    float nearPlane = 0.1f;
    float farPlane = 2000.0f;

    glm::vec3 position{0.0f, 3.0f, 8.0f};
    float yaw = 0.0f;            // radians, 0 => looking -Z
    float pitch = 0.0f;          // radians, positive => looking up

    float exposure = 1.0f;

    glm::mat4 viewMatrix() const {
        return glm::lookAt(position, position + forward(), up());
    }

    glm::mat4 projectionMatrix(float aspect) const {
        return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
    }

    glm::vec3 forward() const {
        return glm::vec3(
            std::cos(pitch) * std::sin(yaw),
            std::sin(pitch),
            -std::cos(pitch) * std::cos(yaw));
    }

    glm::vec3 right() const {
        return glm::vec3(std::cos(yaw), 0.0f, std::sin(yaw));
    }

    glm::vec3 up() const {
        return glm::cross(right(), forward());
    }

    // Projection with an arbitrary near clip plane (Lengyel's oblique frustum).
    // Used for water reflections so that geometry below the water plane is clipped.
    glm::mat4 obliqueProjection(float aspect, const glm::vec4& clipPlaneWorld) const {
        glm::mat4 proj = projectionMatrix(aspect);
        glm::mat4 view = viewMatrix();
        glm::mat4 viewProj = proj * view;

        glm::vec4 c = glm::transpose(glm::inverse(viewProj)) * clipPlaneWorld;
        if (c.w < 0.0f) { c = -c; }

        glm::vec4 q;
        q.x = (glm::sign(c.x) + proj[0][2]) / proj[0][0];
        q.y = (glm::sign(c.y) + proj[1][2]) / proj[1][1];
        q.z = -1.0f;
        q.w = (1.0f + proj[2][2]) / proj[2][3];

        float m = 1.0f / glm::dot(c, q);

        proj[2][0] = c.x * m;
        proj[2][1] = c.y * m;
        proj[2][2] = c.z * m + 1.0f;
        proj[2][3] = c.w * m;
        return proj;
    }
};

} // namespace lix
