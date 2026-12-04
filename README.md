# LixEngine

Moteur de jeu 3D natif en **C++ / OpenGL 3.3 core**, avec éditeur intégré, rendu type AAA
(PBR, ciel atmosphérique, eau réfléchissante, ombres douces, HDR/bloom), physique simple,
scripts de gameplay et sérialisation JSON.

> Objectif : un moteur **simple, accessible et rapide à comprendre**, pour créer des jeux
> avec un rendu haut de gamme — sans la complexité d'un Unreal Engine.

## Fonctionnalités

### Rendu (OpenGL 3.3 core, HDR)
- **PBR** (Cook-Torrance GGX : metallic/roughness, émissif, albedo map)
- **Ciel atmosphérique** procédural (diffusion Rayleigh/Mie, disque solaire, étoiles la nuit, turbidité réglable)
- **Cycle jour/nuit** piloté par `Environment::timeOfDay` (soleil, couleurs, ambiance)
- **Eau** avec reflets planaires (caméra miroir + projection oblique), vagues de Gerstner, fresnel, écume
- **Ombres** directionnelles avec PCF 5x5
- **HDR** (RGBA16F, MSAA 4x), **bloom** multi-passes, **tonemapping ACES** + gamma
- **Brouillard exponentiel**, lumières ponctuelles (jusqu'à 8)

### Éditeur intégré (ImGui + ImGuizmo)
- Hiérarchie, inspecteur complet (tous les composants), viewport avec picking
- Gizmos translation/rotation/échelle (T / R / G)
- Panneau Environnement : heure du jour, brouillard, bloom, exposition, niveau d'eau, réglages rendu
- Console de logs, statistiques de rendu
- Mode **Lecture / Arrêt** (F5/F10) avec sauvegarde/restauration de l'état d'édition
- Navigation caméra : clic droit + ZQSD/WASD, molette pour la vitesse

### Gameplay
- **ECS** simple : entités stables + composants (`Transform`, `MeshRenderer`, `Light`, `Camera`, `RigidBody`, `BoxCollider`, `Script`, `Environment`)
- **Scripts C++** : hériter de `scene::Script` (`onStart/onUpdate/onDestroy/onCollision`), enregistrement par macro `LIX_REGISTER_SCRIPT`
- **Physique AABB** : gravité, collisions boîtes, triggers, callbacks script, castBox (sweep)
- **Sérialisation JSON** des scènes (format `lix-scene` v1)

## Prérequis

- CMake >= 3.16
- Compilateur C++20 (GCC 11+, Clang 13+, MSVC 2019+)
- Un SDK OpenGL classique : **X11 + OpenGL** sous Linux (`libx11-dev libgl1-mesa-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev`), SDK Windows standard sous Windows

Toutes les dépendances (GLFW, GLM, Dear ImGui, ImGuizmo, stb_image, nlohmann/json) sont
**incluses dans `vendor/`** : aucune installation externe nécessaire.

## Compiler

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Sous Linux, si GLFW ne se configure pas faute de Wayland, forcer X11 :

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DLIX_USE_WAYLAND=OFF
cmake --build build -j
```

Binaires produits dans `build/bin/` :

| Binaire        | Rôle                                        |
|----------------|---------------------------------------------|
| `lix-editor`   | L'éditeur de scènes                         |
| `showcase`     | Démo rendu AAA (eau, jour/nuit, PBR)        |
| `platformer`   | Mini-jeu de plateforme (scripts + physique) |
| `lix_tests`    | Tests unitaires (build/tests/)              |

## Lancer

```bash
./build/bin/lix-editor      # editeur
./build/bin/showcase        # demo rendu
./build/bin/platformer      # mini-jeu (ZQSD/WASD + Espace)
```

Les exemples trouvent automatiquement les shaders/ressources (`assets/`), ou via la variable
d'environnement `LIX_ASSETS=/chemin/vers/assets`.

## Raccourcis de l'éditeur

| Touche        | Action                          |
|---------------|---------------------------------|
| F5 / F10      | Lecture / Arrêt                 |
| T / R / G     | Gizmo translation / rotation / échelle |
| F             | Cadrer l'entité sélectionnée    |
| Suppr         | Supprimer l'entité              |
| Clic droit    | Navigation caméra (ZQSD/WASD+QE)|
| Ctrl+S / Ctrl+O | Sauvegarder / Ouvrir une scène |

## Créer un jeu en 3 étapes

1. Ouvrir `lix-editor`, créer la scène (+Cube, +Sphere, +Lampe...)
2. Régler l'environnement (heure du jour, eau, brouillard)
3. Sauvegarder la scène en JSON et charger le fichier dans un binaire `main()`
   (voir `examples/`), ou écrire des scripts C++ pour le gameplay

Guide complet : [docs/GUIDE_CREATION_JEU.md](docs/GUIDE_CREATION_JEU.md)
Architecture : [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## Exemple de script

```cpp
#include "lix/Script/Script.hpp"
#include "lix/Scene/World.hpp"
#include "lix/Core/Input.hpp"

using namespace lix;

class MonJoueur : public scene::Script {
public:
    void onUpdate(World& world, Entity self, float dt) override {
        Transform* t = world.getTransform(self);
        if (Input::keyDown(GLFW_KEY_D)) t->position.x += 5.0f * dt;
    }
};

LIX_REGISTER_SCRIPT("MonJoueur", MonJoueur)
```

## Tests

```bash
cmake --build build -j --target lix_tests
./build/tests/lix_tests
```

## Licence

MIT — voir [LICENSE](LICENSE).
