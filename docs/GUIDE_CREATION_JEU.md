# Guide de creation de jeu avec LixEngine

Ce guide montre comment creer un jeu complet avec LixEngine, du premier cube
jusqu'au binaire jouable. Duree estimee : 20 minutes.

## 1. Lancer l'editeur

```bash
./build/bin/lix-editor
```

Une scene par defaut s'ouvre : sol, quelques cubes, une lampe. La fenetre
Viewport affiche le rendu final (meme rendu que le jeu) ; les autres panneaux
gerent la scene.

Navigation : **clic droit** pour regarder autour, **ZQSD/WASD** pour bouger,
**molette** pour la vitesse, **Q/E** (ou A/E) pour monter/descendre.

## 2. Construire une scene

Dans la fenetre **Hierarchie** :

- `+Cube`, `+Sphere`, `+Lampe`, `+Vide` creent des entites
- clic sur une entite pour la selectionner, double-clic pour cadrer la camera
- `Suppr` supprime l'entite selectionnee

Dans l'**Inspecteur**, editez les composants :

- **Transform** : position, rotation, echelle (glisser les valeurs)
- **Mesh Renderer** : mesh (cube, sphere, plan, eau, quad, modeles OBJ),
  materiau (couleur, metallic, roughness, emissif)
- **Rigid Body** : gravite, masse, rebond — laissez `Statique` coche pour les
  murs et sols
- **Box Collider** : demi-dimensions de la boite de collision ; cochez
  `Trigger` pour une zone detectee sans blocage (pieces, checkpoints)
- **Script** : nom d'un script C++ enregistre (voir section 5)

Ajoutez des composants avec le menu deroulant `+ Composant`.

## 3. Regler l'environnement

Le panneau **Environnement** pilote le rendu global :

| Parametre      | Effet                                            |
|----------------|--------------------------------------------------|
| Heure du jour  | Position du soleil (0-24 h) et couleur du ciel   |
| Vitesse temps  | Heures par seconde (0.1 = cycle jour/nuit doux)  |
| Turbidite      | Brume atmospherique du ciel                      |
| Intensite sol. | Force du soleil                                  |
| Brouillard     | Densite et couleur du fog exponentiel            |
| Bloom          | Force et seuil du halo lumineux                  |
| Exposition     | Exposition tonemapping                           |
| Niveau d'eau   | Hauteur Y du plan d'eau (-1000 = pas d'eau)      |

## 4. Sauvegarder la scene

`Fichier > Sauvegarder` (ou Ctrl+S) ecrit un fichier JSON `*.lixscene`
(format `lix-scene` v1). `Fichier > Ouvrir` (Ctrl+O) recharge une scene.

## 5. Ecrire des scripts C++

Un script est une classe C++ derivant de `scene::Script` :

```cpp
#include "lix/Core/Input.hpp"
#include "lix/Scene/World.hpp"
#include "lix/Script/Script.hpp"

using namespace lix;

class Joueur : public scene::Script {
public:
    void onUpdate(World& world, Entity self, float dt) override {
        Transform* t = world.getTransform(self);
        if (!t) return;

        if (Input::keyDown(GLFW_KEY_D)) t->position.x += 5.0f * dt;
        if (Input::keyDown(GLFW_KEY_A)) t->position.x -= 5.0f * dt;

        RigidBody* rb = world.getRigidBody(self);
        if (rb && Input::keyPressed(GLFW_KEY_SPACE) && rb->grounded)
            rb->velocity.y = 8.0f;
    }

    void onCollision(World& world, Entity self, Entity other) override {
        Name* n = world.getName(other);
        if (n && n->name.rfind("Piece", 0) == 0)
            world.destroyEntity(other); // a differer si pendant la physique
    }
};

LIX_REGISTER_SCRIPT("Joueur", Joueur)
```

Placez le fichier dans votre projet et ajoutez-le a votre `CMakeLists.txt` :

```cmake
add_executable(mon_jeu main.cpp Joueur.cpp)
target_link_libraries(mon_jeu PRIVATE lixengine)
```

Callbacks disponibles : `onStart`, `onUpdate` (chaque frame), `onDestroy`,
`onCollision` (solides et triggers).

## 6. Charger la scene dans un jeu

```cpp
#include "lix/Render/Renderer.hpp"
#include "lix/Scene/SceneSerializer.hpp"
#include "lix/Scene/World.hpp"

int main() {
    // ... fenetre + gl::Load + renderer.init() (voir examples/showcase/main.cpp)

    lix::World world;
    lix::SceneSerializer::loadFile(world, "ma_scene.lixscene");
    world.startScripts();

    lix::Camera camera;
    while (!window.shouldClose()) {
        lix::Time::beginFrame();
        lix::Input::newFrame();
        window.pollEvents();

        world.updateScripts(lix::Time::deltaTime());
        physics.step(world, lix::Time::deltaTime());

        renderer.render(world, camera, aspect, lix::Time::elapsed());
        // blit de renderer.outputTexture() a l'ecran
        window.swapBuffers();
    }
}
```

Les examples `examples/showcase` et `examples/platformer` sont des modeles
complets a copier.

## 7. Tester le gameplay dans l'editeur

Le bouton **Lire** (ou F5) copie la scene, lance les scripts et la physique :
vous pouvez jouer directement dans le viewport. **Arret** (F10) restaure la
scene d'edition intacte.

## Conseils

- L'eau se configure entierement via `Environment::waterLevel` et le materiau
  du plan d'eau (vagues, couleurs profonde/peu profonde).
- Limitez les lumieres ponctuelles a 8 ; pour eclairer large, jouez sur
  l'heure du jour.
- Les pieces/bonus = collider trigger + script de rotation (voir `SpinScript`
  dans `examples/platformer/`).
- Utilisez `LIX_ASSETS` si vos shaders sont ailleurs que dans `assets/`.
