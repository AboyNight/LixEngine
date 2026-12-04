#include "Editor.hpp"

#include "lix/Assets/AssetManager.hpp"
#include "lix/Core/Log.hpp"
#include "lix/Physics/PhysicsWorld.hpp"
#include "lix/Core/Time.hpp"
#include "lix/Render/GL.hpp"
#include "lix/Render/Texture.hpp"
#include "lix/Scene/SceneSerializer.hpp"
#include "lix/Script/Script.hpp"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <ImGuizmo.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/matrix_decompose.hpp>

namespace lix {

static const char* GIZMO_NAMES[3] = {"Translation", "Rotation", "Echelle"};

static void addLightMarker(World& world, Entity e, const glm::vec3& color) {
    MeshRenderer& mr = world.add(e, MeshRenderer{});
    mr.meshId = "sphere";
    mr.material.type = Material::Type::Unlit;
    mr.material.emissive = color;
    mr.material.emissiveIntensity = 2.0f;
    mr.castShadows = false;
    world.getTransform(e)->scale = glm::vec3(0.15f);
}

int Editor::run() {
    if (!init()) return 1;
    m_running = true;
    while (m_running && !m_window.shouldClose()) {
        Time::beginFrame();
        Input::newFrame();
        m_window.pollEvents();

        if (Input::keyPressed(GLFW_KEY_ESCAPE)) m_running = false;
        frame();

        m_window.swapBuffers();
    }
    shutdown();
    return 0;
}

bool Editor::init() {
    if (!Window::initGlfw()) return false;
    if (!m_window.create(WindowDesc{})) return false;
    m_window.makeContextCurrent();
    m_window.setVSync(true);

    if (!gl::Load(reinterpret_cast<void* (*)(const char*)>(glfwGetProcAddress))) {
        LIX_ERROR("Echec du chargement d'OpenGL");
        return false;
    }

    if (!m_renderer.init()) return false;

    Input::attach(m_window.handle());

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 4.0f;
    ImGui_ImplGlfw_InitForOpenGL(m_window.handle(), true);
    ImGui_ImplOpenGL3_Init("#version 330");

    m_camera.position = glm::vec3(10.0f, 8.0f, 14.0f);
    m_camera.yaw = -0.6f;
    m_camera.pitch = -0.35f;
    m_camera.exposure = 1.0f;

    setDefaultScene();
    return true;
}

void Editor::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    Input::detach(m_window.handle());
    Window::shutdownGlfw();
}

void Editor::setDefaultScene() {
    m_world.clear();
    m_world.name = "Nouvelle scene";
    m_world.environment.timeOfDay = 16.5f;
    m_world.environment.turbidity = 3.0f;
    m_world.environment.fogDensity = 0.0008f;

    static std::shared_ptr<Texture2D> checker;
    if (!checker) {
        checker = std::make_shared<Texture2D>();
        checker->createChecker(512, 512, 8, glm::vec3(0.82f), glm::vec3(0.28f, 0.30f, 0.34f));
    }

    Entity ground = m_world.createEntity("Sol");
    auto& gm = m_world.add(ground, MeshRenderer{});
    gm.meshId = "plane";
    gm.material.albedo = glm::vec4(1.0f);
    gm.material.albedoMap = checker;
    gm.material.roughness = 0.85f;
    gm.material.tiling = glm::vec2(16.0f);
    m_world.getTransform(ground)->scale = glm::vec3(60.0f);
    m_world.add(ground, BoxCollider{});

    Entity cube = m_world.createEntity("Cube laque");
    auto& cm = m_world.add(cube, MeshRenderer{});
    cm.meshId = "cube";
    cm.material.albedo = glm::vec4(0.85f, 0.25f, 0.15f, 1.0f);
    cm.material.metallic = 0.0f;
    cm.material.roughness = 0.3f;
    m_world.getTransform(cube)->position = glm::vec3(0.0f, 1.0f, 0.0f);
    m_world.add(cube, BoxCollider{});

    Entity ball = m_world.createEntity("Sphere or");
    auto& bm = m_world.add(ball, MeshRenderer{});
    bm.meshId = "sphere";
    bm.material.albedo = glm::vec4(1.0f, 0.77f, 0.34f, 1.0f);
    bm.material.metallic = 1.0f;
    bm.material.roughness = 0.12f;
    m_world.getTransform(ball)->position = glm::vec3(3.0f, 1.0f, -2.0f);
    m_world.add(ball, BoxCollider{});

    Entity glow = m_world.createEntity("Cube lumineux");
    auto& wm = m_world.add(glow, MeshRenderer{});
    wm.meshId = "cube";
    wm.material.albedo = glm::vec4(1.0f, 0.6f, 0.2f, 1.0f);
    wm.material.emissive = glm::vec3(1.0f, 0.45f, 0.1f);
    wm.material.emissiveIntensity = 2.5f;
    wm.material.roughness = 0.5f;
    m_world.getTransform(glow)->position = glm::vec3(-3.0f, 0.8f, -2.5f);
    m_world.getTransform(glow)->scale = glm::vec3(0.8f, 0.6f, 0.8f);
    m_world.add(glow, BoxCollider{});

    Entity lamp = m_world.createEntity("Lampe bleue");
    auto& ll = m_world.add(lamp, LightComponent{});
    ll.type = LightComponent::Type::Point;
    ll.color = glm::vec3(0.3f, 0.6f, 1.0f);
    ll.intensity = 18.0f;
    ll.range = 25.0f;
    m_world.getTransform(lamp)->position = glm::vec3(-3.0f, 2.5f, 1.0f);
    addLightMarker(m_world, lamp, ll.color);
}

void Editor::newScene() {
    m_world.clear();
    m_world.name = "Sans titre";
    m_selected = 0;
    m_scenePath.clear();
}

Entity Editor::createEntityAt(const std::string& name, const glm::vec3& pos) {
    Entity e = m_world.createEntity(name);
    m_world.getTransform(e)->position = pos;
    m_selected = e;
    return e;
}

void Editor::deleteSelected() {
    if (m_selected && m_world.alive(m_selected)) m_world.destroyEntity(m_selected);
    m_selected = 0;
}

void Editor::startPlay() {
    m_editBackup = m_world;
    m_playWorld = m_world;
    m_mode = Mode::Play;
    m_playTime = 0.0f;
    m_playWorld.startScripts();
    LIX_INFO("Mode JEU");
}

void Editor::stopPlay() {
    m_playWorld.destroyScripts();
    m_world = m_editBackup;
    m_mode = Mode::Edit;
    LIX_INFO("Mode EDITION (scene restauree)");
}

bool Editor::saveScene(const std::string& path) {
    if (SceneSerializer::saveToFile(m_world, path)) {
        m_scenePath = path;
        return true;
    }
    return false;
}

bool Editor::openScene(const std::string& path) {
    World loaded;
    if (SceneSerializer::loadFromFile(loaded, path)) {
        m_world = loaded;
        m_scenePath = path;
        m_selected = 0;
        return true;
    }
    return false;
}

void Editor::focusCameraOnSelected() {
    const Transform* t = m_world.getTransform(m_selected);
    if (!t) return;
    glm::vec3 target = t->position;
    glm::vec3 dir = m_camera.forward();
    float dist = 8.0f;
    m_camera.position = target - dir * dist + glm::vec3(0.0f, 1.0f, 0.0f);
}

void Editor::dropToGround(Entity e) {
    Transform* t = m_world.getTransform(e);
    if (!t) return;
    glm::vec3 halfExtents =
        m_world.has<BoxCollider>(e) ? m_world.getBoxCollider(e)->halfExtents * t->scale
                                    : t->scale * 0.5f;
    AABB box;
    box.min = t->position - halfExtents;
    box.max = t->position + halfExtents;
    PhysicsWorld::Hit hit;
    glm::vec3 delta(0.0f, -500.0f, 0.0f);
    if (m_physics.castBox(m_world, box, delta, hit)) {
        t->position.y -= glm::length(delta) - hit.depth;
        t->position.y += 0.001f;
    }
}

void Editor::pickEntity(const glm::vec2& ndc) {
    glm::mat4 invViewProj =
        glm::inverse(m_camera.projectionMatrix(m_viewportSize.x / std::max(1.0f, m_viewportSize.y)) *
                     m_camera.viewMatrix());
    glm::vec4 farPoint = invViewProj * glm::vec4(ndc, 1.0f, 1.0f);
    glm::vec3 farP = glm::vec3(farPoint) / farPoint.w;
    glm::vec3 dir = glm::normalize(farP - m_camera.position);

    float bestDist = 1e9f;
    Entity best = 0;
    for (auto& [e, mr] : m_world.meshRenderers()) {
        if (!mr.visible) continue;
        auto mesh = AssetManager::get().get(mr.meshId);
        auto* t = m_world.getTransform(e);
        if (!mesh || !t) continue;
        AABB box = mesh->bounds();
        box.min = box.min * t->scale + t->position;
        box.max = box.max * t->scale + t->position;

        glm::vec3 inv = 1.0f / dir;
        glm::vec3 t0s = (box.min - m_camera.position) * inv;
        glm::vec3 t1s = (box.max - m_camera.position) * inv;
        glm::vec3 tsmaller = (glm::min)(t0s, t1s);
        glm::vec3 tbigger = (glm::max)(t0s, t1s);
        float tmin = (glm::max)((glm::max)(tsmaller.x, tsmaller.y), tsmaller.z);
        float tmax = (glm::min)((glm::min)(tbigger.x, tbigger.y), tbigger.z);
        if (tmax < 0.0f || tmin > tmax) continue;
        float dist = tmin > 0.0f ? tmin : tmax;
        if (dist < bestDist) {
            bestDist = dist;
            best = e;
        }
    }
    m_selected = best;
}

void Editor::frame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    if (m_mode == Mode::Edit && m_viewportFocused &&
        Input::mouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
        Input::setMouseCapture(true);
        m_camera.yaw -= Input::mouseDelta().x * 0.0035f;
        m_camera.pitch -= Input::mouseDelta().y * 0.0035f;
        m_camera.pitch = std::clamp(m_camera.pitch, -1.55f, 1.55f);
    } else if (Input::mouseCaptured() && !Input::mouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
        Input::setMouseCapture(false);
    }

    if (m_mode == Mode::Edit && m_viewportFocused) {
        float speed = m_cameraSpeed * (Input::keyDown(GLFW_KEY_LEFT_SHIFT) ? 3.0f : 1.0f) *
                      Time::deltaTime();
        if (Input::keyDown(GLFW_KEY_W)) m_camera.position += m_camera.forward() * speed;
        if (Input::keyDown(GLFW_KEY_S)) m_camera.position -= m_camera.forward() * speed;
        if (Input::keyDown(GLFW_KEY_A)) m_camera.position -= m_camera.right() * speed;
        if (Input::keyDown(GLFW_KEY_D)) m_camera.position += m_camera.right() * speed;
        if (Input::keyDown(GLFW_KEY_E)) m_camera.position += glm::vec3(0, 1, 0) * speed;
        if (Input::keyDown(GLFW_KEY_Q)) m_camera.position -= glm::vec3(0, 1, 0) * speed;
        if (Input::scrollDelta().y != 0.0f) m_cameraSpeed *= (1.0f + Input::scrollDelta().y * 0.1f);
    }

    World& activeWorld = (m_mode == Mode::Play) ? m_playWorld : m_world;
    if (activeWorld.environment.timeSpeed != 0.0f) {
        activeWorld.environment.timeOfDay =
            std::fmod(activeWorld.environment.timeOfDay +
                          activeWorld.environment.timeSpeed * Time::deltaTime() + 24.0f,
                      24.0f);
    }

    if (m_mode == Mode::Play) {
        m_playTime += Time::deltaTime();
        m_playWorld.updateScripts(Time::deltaTime());
        m_physics.step(m_playWorld, Time::deltaTime());
    }

    if (m_mode == Mode::Edit) {
        if (Input::keyPressed(GLFW_KEY_T)) m_gizmoOperation = 0;
        if (Input::keyPressed(GLFW_KEY_R)) m_gizmoOperation = 1;
        if (Input::keyPressed(GLFW_KEY_G)) m_gizmoOperation = 2;
        if (Input::keyPressed(GLFW_KEY_F)) focusCameraOnSelected();
        if (Input::keyPressed(GLFW_KEY_DELETE)) deleteSelected();
    }

    Camera cam = m_camera;
    float aspect = m_viewportSize.x / std::max(1.0f, m_viewportSize.y);
    if (m_mode == Mode::Play) {
        for (auto& [e, cc] : m_playWorld.cameras()) {
            if (!cc.active) continue;
            auto* t = m_playWorld.getTransform(e);
            if (!t) continue;
            cam.fov = cc.fov;
            cam.nearPlane = cc.nearPlane;
            cam.farPlane = cc.farPlane;
            cam.position = t->position;
            cam.yaw = t->rotation.y;
            cam.pitch = t->rotation.x;
            break;
        }
        m_renderer.settings.showGrid = false;
    } else {
        m_renderer.settings.showGrid = true;
    }
    m_renderer.resize(static_cast<int>(m_viewportSize.x), static_cast<int>(m_viewportSize.y));
    m_renderer.render(activeWorld, cam, aspect, Time::elapsed());

    drawViewport();
    drawMenuBar();
    drawHierarchy();
    drawInspector();
    drawEnvironment();
    drawConsole();
    drawStats();

    ImGui::Render();
    int fw = m_window.framebufferWidth();
    int fh = m_window.framebufferHeight();
    gl::Viewport(0, 0, fw, fh);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::ClearColor(0.08f, 0.08f, 0.1f, 1.0f);
    gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Editor::drawMenuBar() {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("Fichier")) {
        if (ImGui::MenuItem("Nouvelle scene")) newScene();
        ImGui::Separator();
        if (ImGui::MenuItem("Ouvrir...", "Ctrl+O")) m_openPopup = true;
        if (ImGui::MenuItem("Sauvegarder", "Ctrl+S", false, !m_scenePath.empty()))
            saveScene(m_scenePath);
        if (ImGui::MenuItem("Sauvegarder sous...")) m_savePopup = true;
        ImGui::Separator();
        if (ImGui::MenuItem("Quitter", "Echap")) m_running = false;
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Scene")) {
        if (ImGui::MenuItem("Ajouter un cube"))
            createEntityAt("Cube", m_camera.position + m_camera.forward() * 8.0f);
        if (ImGui::MenuItem("Ajouter une sphere"))
            createEntityAt("Sphere", m_camera.position + m_camera.forward() * 8.0f);
        if (ImGui::MenuItem("Ajouter une lumiere")) {
            Entity e = createEntityAt("Lampe", m_camera.position + m_camera.forward() * 8.0f);
            auto* l = m_world.getLight(e);
            if (l) {
                l->type = LightComponent::Type::Point;
                l->intensity = 18.0f;
                addLightMarker(m_world, e, l->color);
            }
        }
        if (ImGui::MenuItem("Importer un modele OBJ...")) m_objPopup = true;
        if (ImGui::MenuItem("Ajouter un plan d'eau")) {
            Entity e = createEntityAt("Eau", glm::vec3(0.0f, -0.5f, 0.0f));
            auto& mr = m_world.add(e, MeshRenderer{});
            mr.meshId = "water";
            mr.material.type = Material::Type::Water;
            m_world.environment.waterLevel = -0.5f;
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Jeu")) {
        if (m_mode == Mode::Edit) {
            if (ImGui::MenuItem("Lecture", "F5")) startPlay();
        } else {
            if (ImGui::MenuItem("Arreter", "F10")) stopPlay();
        }
        ImGui::EndMenu();
    }
    ImGui::Separator();
    if (m_mode == Mode::Edit) {
        if (ImGui::Button("Lire (F5)")) startPlay();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Arreter (F10)")) stopPlay();
        ImGui::PopStyleColor();
    }
    ImGui::SameLine();
    if (ImGui::Button(GIZMO_NAMES[m_gizmoOperation])) m_gizmoOperation = (m_gizmoOperation + 1) % 3;
    ImGui::EndMainMenuBar();

    if (Input::keyPressed(GLFW_KEY_F5) && m_mode == Mode::Edit) startPlay();
    if (Input::keyPressed(GLFW_KEY_F10) && m_mode == Mode::Play) stopPlay();

    if (m_openPopup) ImGui::OpenPopup("Ouvrir une scene");
    if (m_savePopup) ImGui::OpenPopup("Sauvegarder la scene");
    if (m_objPopup) ImGui::OpenPopup("Importer un modele OBJ");

    if (ImGui::BeginPopupModal("Importer un modele OBJ", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Fichier .obj", m_fileBuffer, sizeof(m_fileBuffer));
        if (ImGui::Button("Importer")) {
            std::string path = m_fileBuffer;
            std::string name = path;
            size_t slash = name.find_last_of("/\\");
            if (slash != std::string::npos) name = name.substr(slash + 1);
            size_t dot = name.find_last_of('.');
            if (dot != std::string::npos) name = name.substr(0, dot);
            if (!name.empty() && AssetManager::get().loadOBJ(name, path)) {
                Entity e = createEntityAt(name, m_camera.position + m_camera.forward() * 8.0f);
                m_world.add(e, MeshRenderer{}).meshId = name;
                m_objPopup = false;
                m_fileBuffer[0] = '\0';
                ImGui::CloseCurrentPopup();
            } else {
                LIX_ERROR("Impossible de charger le modele : %s", path.c_str());
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            m_objPopup = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal("Ouvrir une scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Chemin", m_fileBuffer, sizeof(m_fileBuffer));
        if (ImGui::Button("Ouvrir")) {
            if (openScene(m_fileBuffer)) {
                m_openPopup = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            m_openPopup = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Sauvegarder la scene", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Chemin", m_fileBuffer, sizeof(m_fileBuffer));
        if (ImGui::Button("Sauvegarder")) {
            if (saveScene(m_fileBuffer)) {
                m_savePopup = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            m_savePopup = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void Editor::drawHierarchy() {
    ImGui::Begin("Hierarchie");
    if (ImGui::Button("+ Cube")) {
        Entity e = createEntityAt("Cube", m_camera.position + m_camera.forward() * 8.0f);
        auto& mr = m_world.add(e, MeshRenderer{});
        mr.meshId = "cube";
        m_world.add(e, BoxCollider{});
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Sphere")) {
        Entity e = createEntityAt("Sphere", m_camera.position + m_camera.forward() * 8.0f);
        auto& mr = m_world.add(e, MeshRenderer{});
        mr.meshId = "sphere";
        m_world.add(e, BoxCollider{});
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Lampe")) {
        Entity e = createEntityAt("Lampe", m_camera.position + m_camera.forward() * 8.0f);
        auto& l = m_world.add(e, LightComponent{});
        l.type = LightComponent::Type::Point;
        l.intensity = 18.0f;
        addLightMarker(m_world, e, l.color);
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Vide")) createEntityAt("Vide", glm::vec3(0.0f));

    ImGui::Separator();
    const World& w = (m_mode == Mode::Play) ? m_playWorld : m_world;
    ImGui::Text("%zu entites", w.entityCount());
    ImGui::BeginChild("entites", ImVec2(0, 0), true);
    for (Entity e : w.entities()) {
        const Name* n = w.getName(e);
        if (!n) continue;
        ImGui::PushID(static_cast<int>(e));
        bool selected = (m_mode == Mode::Edit && e == m_selected);
        const char* icon = w.getMeshRenderer(e) ? "[M] " : (w.getLight(e) ? "[L] " : "[ ] ");
        std::string label = std::string(icon) + n->name;
        if (ImGui::Selectable(label.c_str(), selected)) {
            if (m_mode == Mode::Edit) m_selected = e;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) focusCameraOnSelected();
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::End();
}

static bool dragVec3(const char* label, glm::vec3& v, float speed = 0.1f) {
    float f[3] = {v.x, v.y, v.z};
    bool changed = ImGui::DragFloat3(label, f, speed);
    if (changed) v = {f[0], f[1], f[2]};
    return changed;
}

void Editor::drawInspector() {
    ImGui::Begin("Inspecteur");
    if (m_mode == Mode::Play) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f),
                           "Mode lecture : l'edition est figee (F10 pour arreter)");
    } else if (!m_selected || !m_world.alive(m_selected)) {
        ImGui::Text("Aucune entite selectionnee.");
    } else {
        Entity e = m_selected;
        Name* n = m_world.getName(e);
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s", n ? n->name.c_str() : "Entity");
        if (ImGui::InputText("##nom", buf, sizeof(buf))) n->name = buf;

        Transform* t = m_world.getTransform(e);
        if (t && ImGui::CollapsingHeader("Transformation", ImGuiTreeNodeFlags_DefaultOpen)) {
            dragVec3("Position", t->position);
            if (ImGui::Button("Poser au sol")) dropToGround(e);
            glm::vec3 deg = glm::degrees(t->rotation);
            if (dragVec3("Rotation (deg)", deg, 0.5f)) t->rotation = glm::radians(deg);
            dragVec3("Echelle", t->scale, 0.05f);
        }

        if (MeshRenderer* mr = m_world.getMeshRenderer(e)) {
            if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Checkbox("Visible", &mr->visible);
                ImGui::Checkbox("Projette des ombres", &mr->castShadows);
                std::string current = mr->meshId.empty() ? "(aucun)" : mr->meshId;
                if (ImGui::BeginCombo("Mesh", current.c_str())) {
                    for (auto& [name, mesh] : AssetManager::get().all()) {
                        if (ImGui::Selectable(name.c_str(), name == mr->meshId)) mr->meshId = name;
                    }
                    ImGui::EndCombo();
                }
                Material& m = mr->material;
                int type = static_cast<int>(m.type);
                const char* types[] = {"Opaque", "Transparent", "Eau", "Non eclaire"};
                if (ImGui::Combo("Type", &type, types, 4)) {
                    m.type = static_cast<Material::Type>(type);
                    if (m.type == Material::Type::Water && t)
                        m_world.environment.waterLevel = t->position.y;
                }
                ImGui::ColorEdit4("Albedo", &m.albedo.r);
                ImGui::SliderFloat("Metallic", &m.metallic, 0.0f, 1.0f);
                ImGui::SliderFloat("Roughness", &m.roughness, 0.02f, 1.0f);
                ImGui::ColorEdit3("Emissif", &m.emissive.r);
                ImGui::SliderFloat("Intensite emissive", &m.emissiveIntensity, 0.0f, 20.0f);
                ImGui::DragFloat2("Tiling", &m.tiling.x, 0.1f, 0.1f, 100.0f);
                if (m.type == Material::Type::Water) {
                    ImGui::SliderFloat("Hauteur des vagues", &m.waveScale, 0.0f, 1.5f);
                    ImGui::SliderFloat("Vitesse des vagues", &m.waveSpeed, 0.0f, 3.0f);
                    ImGui::ColorEdit3("Eau profonde", &m.waterDeep.r);
                    ImGui::ColorEdit3("Eau peu profonde", &m.waterShallow.r);
                }
            }
        }

        if (LightComponent* l = m_world.getLight(e)) {
            if (ImGui::CollapsingHeader("Lumiere", ImGuiTreeNodeFlags_DefaultOpen)) {
                int type = static_cast<int>(l->type);
                const char* types[] = {"Directionnelle", "Ponctuelle", "Projecteur"};
                ImGui::Combo("Type", &type, types, 3);
                l->type = static_cast<LightComponent::Type>(type);
                ImGui::ColorEdit3("Couleur", &l->color.r);
                ImGui::DragFloat("Intensite", &l->intensity, 0.5f, 0.0f, 500.0f);
                if (l->type == LightComponent::Type::Point || l->type == LightComponent::Type::Spot)
                    ImGui::DragFloat("Portee", &l->range, 0.5f, 1.0f, 200.0f);
                if (l->type == LightComponent::Type::Spot) {
                    ImGui::SliderFloat("Angle interieur", &l->innerAngle, 1.0f, 89.0f, "%.0f deg");
                    ImGui::SliderFloat("Angle exterieur", &l->outerAngle, 2.0f, 89.0f, "%.0f deg");
                    if (l->innerAngle > l->outerAngle) l->innerAngle = l->outerAngle;
                    ImGui::Text("Direction : rotation de l'entite");
                }
            }
        }

        if (CameraComponent* c = m_world.getCamera(e)) {
            if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Checkbox("Active (mode jeu)", &c->active);
                ImGui::SliderFloat("FOV", &c->fov, 30.0f, 110.0f);
                ImGui::DragFloat("Near", &c->nearPlane, 0.01f, 0.01f, 10.0f);
                ImGui::DragFloat("Far", &c->farPlane, 5.0f, 10.0f, 5000.0f);
            }
        }

        if (RigidBody* rb = m_world.getRigidBody(e)) {
            if (ImGui::CollapsingHeader("Corps rigide", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Checkbox("Gravite", &rb->useGravity);
                ImGui::Checkbox("Statique", &rb->isStatic);
                ImGui::SliderFloat("Rebond", &rb->bounciness, 0.0f, 1.0f);
                ImGui::SliderFloat("Trainee", &rb->drag, 0.0f, 5.0f);
                ImGui::Text("Au sol : %s", rb->grounded ? "oui" : "non");
                ImGui::Text("Vitesse : %.1f %.1f %.1f", rb->velocity.x, rb->velocity.y,
                            rb->velocity.z);
            }
        }

        if (BoxCollider* bc = m_world.getBoxCollider(e)) {
            if (ImGui::CollapsingHeader("Collision (AABB)", ImGuiTreeNodeFlags_DefaultOpen)) {
                dragVec3("Demi-dimensions", bc->halfExtents, 0.05f);
                ImGui::Checkbox("Capteur (trigger)", &bc->isTrigger);
            }
        }

        if (ScriptComponent* sc = m_world.getScript(e)) {
            if (ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::BeginCombo("Script", sc->scriptName.c_str())) {
                    if (ImGui::Selectable("(aucun)", sc->scriptName.empty()))
                        sc->scriptName.clear();
                    for (auto& [name, factory] : scene::ScriptRegistry::get().all()) {
                        if (ImGui::Selectable(name.c_str(), name == sc->scriptName))
                            sc->scriptName = name;
                    }
                    ImGui::EndCombo();
                }
            }
        }

        if (ImGui::Button("Ajouter un composant")) ImGui::OpenPopup("ajout-composant");
        if (ImGui::BeginPopup("ajout-composant")) {
            if (!m_world.has<MeshRenderer>(e) && ImGui::MenuItem("Mesh")) {
                m_world.add(e, MeshRenderer{});
                ImGui::CloseCurrentPopup();
            }
            if (!m_world.has<LightComponent>(e) && ImGui::MenuItem("Lumiere")) {
                m_world.add(e, LightComponent{});
                ImGui::CloseCurrentPopup();
            }
            if (!m_world.has<CameraComponent>(e) && ImGui::MenuItem("Camera")) {
                m_world.add(e, CameraComponent{});
                ImGui::CloseCurrentPopup();
            }
            if (!m_world.has<RigidBody>(e) && ImGui::MenuItem("Corps rigide")) {
                m_world.add(e, RigidBody{});
                ImGui::CloseCurrentPopup();
            }
            if (!m_world.has<BoxCollider>(e) && ImGui::MenuItem("Collision")) {
                m_world.add(e, BoxCollider{});
                ImGui::CloseCurrentPopup();
            }
            if (!m_world.has<ScriptComponent>(e) && ImGui::MenuItem("Script")) {
                m_world.add(e, ScriptComponent{});
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Supprimer l'entite")) deleteSelected();
        ImGui::PopStyleColor();
    }
    ImGui::End();
}

void Editor::drawViewport() {
    ImGui::SetNextWindowPos(ImVec2(0, ImGui::GetFrameHeight()));
    ImGui::SetNextWindowSize(
        ImVec2(ImGui::GetIO().DisplaySize.x - 340.0f,
               ImGui::GetIO().DisplaySize.y - ImGui::GetFrameHeight()));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("Viewport", nullptr,
                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();

    ImVec2 size = ImGui::GetContentRegionAvail();
    m_viewportSize = glm::vec2(std::max(64.0f, size.x), std::max(64.0f, size.y));
    m_viewportPos = glm::vec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y);

    ImGui::Image(static_cast<ImTextureID>(m_renderer.outputTexture()),
                 ImVec2(m_viewportSize.x, m_viewportSize.y), ImVec2(0, 1), ImVec2(1, 0));

    m_viewportFocused = ImGui::IsWindowFocused() && ImGui::IsItemHovered();
    m_viewportHovered = ImGui::IsItemHovered();

    if (m_mode == Mode::Edit && m_viewportHovered && ImGui::IsMouseClicked(0) &&
        !ImGuizmo::IsOver() && !ImGuizmo::IsUsing()) {
        ImVec2 mouse = ImGui::GetMousePos();
        glm::vec2 ndc((mouse.x - m_viewportPos.x) / m_viewportSize.x * 2.0f - 1.0f,
                      1.0f - (mouse.y - m_viewportPos.y) / m_viewportSize.y * 2.0f);
        pickEntity(ndc);
    }

    drawGizmo();

    ImGui::SetCursorScreenPos(ImVec2(m_viewportPos.x + 10.0f, m_viewportPos.y + 10.0f));
    ImGui::BeginGroup();
    ImGui::TextColored(ImVec4(1, 1, 1, 0.55f),
                       "Clic droit + souris : regarder | WASD : bouger | E/Q : monter/descendre");
    ImGui::TextColored(ImVec4(1, 1, 1, 0.55f),
                       "Molette : vitesse | T/R/G : gizmo | F : centrer | Suppr : supprimer");
    ImGui::Checkbox("Aimanter (ou maintenir Ctrl)", &m_snap);
    if (m_snap) {
        ImGui::SetNextItemWidth(120.0f);
        ImGui::DragFloat("Pas translation", &m_snapTranslate, 0.05f, 0.05f, 10.0f, "%.2f m");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100.0f);
        ImGui::DragFloat("Pas rotation", &m_snapRotate, 1.0f, 1.0f, 90.0f, "%.0f deg");
    }
    ImGui::EndGroup();

    ImGui::End();
}

void Editor::drawGizmo() {
    if (m_mode != Mode::Edit || !m_selected || !m_world.alive(m_selected)) return;
    Transform* t = m_world.getTransform(m_selected);
    if (!t) return;

    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(m_viewportPos.x, m_viewportPos.y, m_viewportSize.x, m_viewportSize.y);

    static const ImGuizmo::OPERATION ops[3] = {ImGuizmo::TRANSLATE, ImGuizmo::ROTATE,
                                               ImGuizmo::SCALE};
    float aspect = m_viewportSize.x / std::max(1.0f, m_viewportSize.y);
    glm::mat4 view = m_camera.viewMatrix();
    glm::mat4 proj = m_camera.projectionMatrix(aspect);
    glm::mat4 model = t->matrix();

    float viewArr[16], projArr[16], modelArr[16];
    memcpy(viewArr, &view[0][0], 16 * sizeof(float));
    memcpy(projArr, &proj[0][0], 16 * sizeof(float));
    memcpy(modelArr, &model[0][0], 16 * sizeof(float));

    bool snapActive = m_snap || ImGui::IsKeyDown(ImGuiMod_Ctrl);
    float snapValues[3] = {0.0f, 0.0f, 0.0f};
    if (snapActive) {
        float s = m_gizmoOperation == 0 ? m_snapTranslate
                 : m_gizmoOperation == 1 ? m_snapRotate
                                         : m_snapScale;
        snapValues[0] = snapValues[1] = snapValues[2] = s;
    }
    ImGuizmo::Manipulate(viewArr, projArr, ops[m_gizmoOperation], ImGuizmo::LOCAL, modelArr,
                         nullptr, snapActive ? snapValues : nullptr);
    if (ImGuizmo::IsUsing()) {
        glm::mat4 newModel = glm::make_mat4(modelArr);        glm::vec3 scale;
        glm::quat rotation;
        glm::vec3 translation;
        glm::vec3 skew;
        glm::vec4 perspective;
        glm::decompose(newModel, scale, rotation, translation, skew, perspective);
        t->position = translation;
        t->scale = scale;
        t->rotation = glm::eulerAngles(rotation);
    }
}

void Editor::drawEnvironment() {
    ImGui::Begin("Environnement");
    World& w = (m_mode == Mode::Play) ? m_playWorld : m_world;
    Environment& env = w.environment;

    ImGui::Text("Cycle jour/nuit");
    ImGui::SliderFloat("Heure", &env.timeOfDay, 0.0f, 24.0f, "%.1f h");
    ImGui::SliderFloat("Vitesse du temps", &env.timeSpeed, 0.0f, 2.0f, "%.2f h/s");
    ImGui::Separator();
    ImGui::Text("Atmosphere");
    ImGui::SliderFloat("Turbidite", &env.turbidity, 0.0f, 10.0f);
    ImGui::SliderFloat("Intensite du soleil", &env.sunIntensity, 0.0f, 3.0f);
    ImGui::Separator();
    ImGui::Text("Brouillard");
    ImGui::SliderFloat("Densite", &env.fogDensity, 0.0f, 0.01f, "%.4f");
    ImGui::ColorEdit3("Couleur", &env.fogColor.r);
    ImGui::Separator();
    ImGui::Text("Post-traitement");
    ImGui::SliderFloat("Bloom (force)", &env.bloomStrength, 0.0f, 0.5f);
    ImGui::SliderFloat("Bloom (seuil)", &env.bloomThreshold, 0.0f, 3.0f);
    ImGui::SliderFloat("Exposition", &env.exposure, 0.1f, 4.0f);
    m_camera.exposure = env.exposure;
    ImGui::Separator();
    ImGui::Text("Eau globale");
    bool hasWater = env.waterLevel > -999.0f;
    if (ImGui::Checkbox("Plan d'eau actif", &hasWater)) {
        env.waterLevel = hasWater ? -0.5f : -1000.0f;
    }
    if (hasWater) ImGui::DragFloat("Niveau de l'eau", &env.waterLevel, 0.05f, -50.0f, 50.0f);
    ImGui::Separator();
    ImGui::Text("Rendu");
    ImGui::Checkbox("Ombres", &m_renderer.settings.shadows);
    ImGui::Checkbox("Bloom", &m_renderer.settings.bloom);
    ImGui::Checkbox("Grille", &m_renderer.settings.showGrid);
    ImGui::Checkbox("Fil de fer", &m_renderer.settings.wireframe);
    ImGui::End();
}

void Editor::drawConsole() {
    ImGui::Begin("Console");
    ImGui::Text("%zu messages", Log::entries().size());
    ImGui::BeginChild("logs", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
    for (const auto& entry : Log::entries()) {
        ImVec4 color = entry.level == LogLevel::Error
                           ? ImVec4(1.0f, 0.4f, 0.4f, 1.0f)
                           : entry.level == LogLevel::Warn
                                 ? ImVec4(1.0f, 0.8f, 0.3f, 1.0f)
                                 : entry.level == LogLevel::Info ? ImVec4(0.6f, 0.9f, 1.0f, 1.0f)
                                                                 : ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
        ImGui::TextColored(color, "[%s] %s", entry.time.c_str(), entry.text.c_str());
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4.0f) ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::End();
}

void Editor::drawStats() {
    ImGui::Begin("Statistiques");
    ImGui::Text("FPS : %.0f", Time::fps());
    ImGui::Text("Delta : %.2f ms", Time::deltaTime() * 1000.0f);
    ImGui::Text("Draw calls : %d", m_renderer.stats.drawCalls);
    ImGui::Text("Triangles : %d", m_renderer.stats.triangles);
    ImGui::Text("Entites : %zu", ((m_mode == Mode::Play) ? m_playWorld : m_world).entityCount());
    ImGui::Text("Mode : %s", m_mode == Mode::Play ? "JEU" : "EDITION");
    if (m_mode == Mode::Play) ImGui::Text("Temps de jeu : %.1f s", m_playTime);
    ImGui::Separator();
    ImGui::Text("Resolution : %d x %d", m_renderer.width(), m_renderer.height());
    ImGui::End();
}

} // namespace lix
