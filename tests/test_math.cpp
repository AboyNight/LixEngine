#include "lix/Render/Camera.hpp"
#include "lix/Scene/Components.hpp"

#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include <cmath>
#include <cstdio>

namespace {

int g_failures = 0;

void expect(bool cond, const char* what) {
    if (!cond) {
        std::printf("  ECHEC: %s\n", what);
        g_failures++;
    }
}

} // namespace

int runMathTests() {
    std::printf("[math] transform\n");
    {
        lix::Transform t;
        t.position = glm::vec3(1.0f, 2.0f, 3.0f);
        t.scale = glm::vec3(2.0f);
        glm::vec4 p = t.matrix() * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        expect(glm::abs(p.x - 1.0f) < 1e-5f && glm::abs(p.y - 2.0f) < 1e-5f &&
                   glm::abs(p.z - 3.0f) < 1e-5f,
               "position appliquee");

        lix::Transform r;
        r.rotation = glm::vec3(0.0f, glm::radians(90.0f), 0.0f);
        glm::vec3 fwd = r.forward();
        expect(std::abs(fwd.x + 1.0f) < 1e-4f, "rotation Y de 90deg oriente vers -X");
    }

    std::printf("[math] camera\n");
    {
        lix::Camera cam;
        cam.position = glm::vec3(0.0f);
        cam.yaw = 0.0f;
        cam.pitch = 0.0f;
        glm::vec3 f = cam.forward();
        expect(std::abs(f.z + 1.0f) < 1e-5f && std::abs(f.x) < 1e-6f, "forward = -Z par defaut");

        glm::mat4 proj = cam.projectionMatrix(16.0f / 9.0f);
        glm::vec4 clip = proj * glm::vec4(0.0f, 0.0f, -cam.nearPlane, 1.0f);
        expect(std::abs(clip.z / clip.w + 1.0f) < 1e-4f, "near plane projete sur -1");

        // Oblique projection: plane y=0 with camera above
        cam.position = glm::vec3(0.0f, 5.0f, 0.0f);
        cam.pitch = glm::radians(-90.0f); // look straight down
        glm::mat4 oblique = cam.obliqueProjection(1.0f, glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
        glm::vec4 below = oblique * cam.viewMatrix() * glm::vec4(0.0f, -2.0f, 0.0f, 1.0f);
        float ndcZ = below.z / below.w;
        expect(ndcZ >= 0.99f || below.w <= 0.0f, "geometrie sous le plan clippee");
    }

    std::printf("[math] environnement\n");
    {
        lix::Environment env;
        env.timeOfDay = 12.0f;
        glm::vec3 noon = env.sunDirection();
        expect(noon.y > 0.9f, "soleil au zenith a midi");
        env.timeOfDay = 0.0f;
        expect(env.sunDirection().y < 0.0f, "soleil sous l'horizon a minuit");
    }

    return g_failures;
}
