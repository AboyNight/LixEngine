#include "lix/Scene/World.hpp"
#include "lix/Script/Script.hpp"

#include <cstdio>
#include <cstring>

using namespace lix;

namespace {

int g_failures = 0;

void expect(bool cond, const char* what) {
    if (!cond) {
        std::printf("  ECHEC: %s\n", what);
        g_failures++;
    }
}

class TestScript : public lix::scene::Script {
public:
    void onStart(lix::World&, lix::Entity) override { starts++; }
    void onUpdate(lix::World&, lix::Entity, float dt) override { updates += dt; }
    static inline int starts = 0;
    static inline float updates = 0.0f;
};

} // namespace

int runSceneTests() {
    std::printf("[scene] cycle de vie des entites\n");
    {
        lix::World world;
        lix::Entity e = world.createEntity("Cube");
        expect(world.alive(e), "entite vivante apres creation");
        expect(world.getName(e) && world.getName(e)->name == "Cube", "nom affecte");
        expect(world.getTransform(e) != nullptr, "transform fourni par defaut");

        lix::Entity e2 = world.createEntity("Autre");
        world.destroyEntity(e2);
        expect(!world.alive(e2), "entite morte apres destruction");
        lix::Entity e3 = world.createEntity("Recyclage");
        expect(e3 == e2, "id recycle");
        expect(world.alive(e) && world.alive(e3), "les autres entites survivent");
    }

    std::printf("[scene] composants\n");
    {
        lix::World world;
        lix::Entity e = world.createEntity();
        world.add(e, lix::RigidBody{});
        world.add(e, lix::BoxCollider{});
        expect(world.has<RigidBody>(e) && world.has<BoxCollider>(e), "composants ajoutes");
        world.getRigidBody(e)->velocity = glm::vec3(1.0f, 0.0f, 0.0f);
        expect(world.get<RigidBody>(e)->velocity.x == 1.0f, "composant modifiable via get<T>");
        world.remove<BoxCollider>(e);
        expect(!world.has<BoxCollider>(e), "composant retire");
    }

    std::printf("[scene] copie du monde (play/stop de l'editeur)\n");
    {
        lix::World world;
        lix::Entity e = world.createEntity("Balle");
        world.add(e, lix::RigidBody{});
        world.getRigidBody(e)->velocity = glm::vec3(0.0f, 5.0f, 0.0f);

        lix::World backup = world;
        world.getRigidBody(e)->velocity.y = 99.0f;
        expect(backup.getRigidBody(e)->velocity.y == 5.0f,
               "la sauvegarde n'est pas corrompue par les modifications");
    }

    std::printf("[scene] scripts\n");
    {
        lix::scene::ScriptRegistry::get().registerScript(
            "TestScript", [] { return std::static_pointer_cast<lix::scene::Script>(
                                      std::make_shared<TestScript>()); });

        lix::World world;
        lix::Entity e = world.createEntity("Scripted");
        TestScript::starts = 0;
        TestScript::updates = 0.0f;
        world.add(e, lix::ScriptComponent{"TestScript"});
        world.startScripts();
        world.updateScripts(0.5f);
        world.updateScripts(0.25f);
        expect(TestScript::starts == 1, "onStart appele une fois");
        expect(std::abs(TestScript::updates - 0.75f) < 1e-4f, "onUpdate cumule le deltaTime");
        world.destroyScripts();
        expect(world.getScript(e)->instance == nullptr, "instance detruite");
    }

    return g_failures;
}
