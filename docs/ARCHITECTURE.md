# Architecture de LixEngine

LixEngine est un moteur 3D natif C++20 / OpenGL 3.3 core organise en couches :
coeur (fenetre, entrees, temps), rendu (HDR/PBR), scene (ECS, serialisation),
physique, scripts, editeur et exemples.

```
LixEngine/
├── engine/                Bibliotheque liee par l'editeur et les jeux (lixengine)
│   ├── include/lix/       API publique
│   │   ├── Core/          Log, Time, Window, Input
│   │   ├── Render/        GL (loader), Shader, Texture, Mesh, Material,
│   │   │                  Framebuffer, Camera, Renderer
│   │   ├── Scene/         Components, World, SceneSerializer
│   │   ├── Physics/       PhysicsWorld (AABB)
│   │   ├── Script/        Script, ScriptRegistry
│   │   └── Assets/        AssetManager (primitives + OBJ)
│   └── src/               Implementation (liste dans src.cmake)
├── editor/                Editeur ImGui (lixeditor + binaire lix-editor)
├── examples/              showcase (demo rendu) et platformer (mini-jeu)
├── assets/shaders/        Shaders GLSL partages (editeur + exemples)
├── tests/                 Tests unitaires (math, scene, scripts)
└── vendor/                Dependances : GLFW, GLM, ImGui, ImGuizmo, stb, json, GL headers
```

## Le coeur

- **Window** : fenetre GLFW + contexte OpenGL, redimensionnement.
- **Input** : etat global rafraichi par callbacks GLFW ; `keyDown/keyPressed`,
  souris, capture du curseur. `Input::newFrame()` a appeler une fois par frame.
- **Time** : `beginFrame()` calcule delta, temps ecoule et FPS.
- **Log** : macros LIX_TRACE/INFO/WARN/ERROR + anneau de 512 entrees que la
  console de l'editeur affiche.

## Le rendu

**Renderer** orchestre toutes les passes pour produire une image tonemappee
exposee via `outputTexture()` (affichee par l'editeur ou blittee a l'ecran par
les exemples) :

1. **Ombres** : carte de profondeur orthographique (face culling avant, PCF 5x5).
2. **Reflexion** : camera miroir au niveau d'eau + projection oblique (Lengyel),
   rendu de la scene dans une texture HDR.
3. **Scene principale** : RGBA16F + MSAA ; ciel procedural puis geometrie.
4. **Resolve** MSAA vers texture.
5. **Bloom** : luminance haute a demi-resolution, flou gaussien H/V x2.
6. **Composite** : ACES + gamma + exposition vers la texture de sortie.

Le soleil est **global** (dirige par `Environment::timeOfDay`), pas une entite :
une seule source directionnelle coherente avec le ciel. Les lumieres ponctuelles
sont des entites `LightComponent` (max 8 dans le shader PBR).

**Camera** : vue lookAt, projection perspective, et `obliqueProjection()` pour
cliper les reflexions au plan d'eau.

**Loader GL** : les fonctions OpenGL sont resolues via `glfwGetProcAddress` par
une liste X-macro (`LIX_GL_PROC_LIST`) ; appel : `lix::gl::Load(glfwGetProcAddress)`.
Les constantes (`GL_TRIANGLES`...) viennent de `glcorearb.h`.

## La scene

- **World** : registre d'entites (ids stables recyclables) avec un pool
  `unordered_map<Entity, T>` par type de composant. World est **copiable** :
  l'editeur copie le monde pour le mode Lecture, puis restaure l'edition.
- **Composants** : Name, Transform (euler YXZ), MeshRenderer, LightComponent,
  CameraComponent, RigidBody, BoxCollider, ScriptComponent, Environment.
- **SceneSerializer** : format JSON `lix-scene` v1 (save/load fichier et
  toJson/fromJson pour les tests).
- **AssetManager** : generateurs de primitives (cube, sphere, plan, grille d'eau,
  quad) et chargeur OBJ.

## La physique

**PhysicsWorld** : integrateur AABB (gravite -18 par defaut, sous-pas) qui
resout les collisions sur l'axe de penetration minimale, distingue solides et
triggers, et appelle `Script::onCollision`. `castBox` permet un sweep (recherche
de sol au sol du joueur, etc.).

## Les scripts

Heriter de `scene::Script`, surcharger ce qui est utile, enregistrer :

```cpp
LIX_REGISTER_SCRIPT("Nom", MaClasse)
```

`World::startScripts/updateScripts/destroyScripts` gerent le cycle de vie. Les
scripts references par `ScriptComponent::scriptName` sont instancies par le
`ScriptRegistry` (statique : chaque fichier .cpp enregistre ses classes).

## L'editeur

Un seul programme ImGui : menu Fichier/Scene/Jeu, Hierarchie, Inspecteur,
Viewport (texture du renderer + picking rayon/AABB + gizmo ImGuizmo +
decomposition glm), Environnement, Console, Statistiques. Le mode Lecture
sauvegarde le monde edite, en instancie une copie, lance scripts + physique ;
l'Arret restaure l'etat d'edition.

## Les exemples

- **showcase** : sol + eau (`waterLevel`), six spheres PBR (metal/rugosite
  variables), lampe ponctuelle, cycle jour/nuit anime, camera orbitale.
- **platformer** : scene generee (plateformes, pieces triggers avec script Spin),
  joueur avec RigidBody + BoxCollider + script PlayerController (ZQSD/WASD +
  saut), physique par pas fixes, compteur de pieces dans le titre de fenetre.
