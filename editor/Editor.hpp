#pragma once

#include "lix/Core/Input.hpp"
#include "lix/Core/Window.hpp"
#include "lix/Physics/PhysicsWorld.hpp"
#include "lix/Render/Camera.hpp"
#include "lix/Render/Renderer.hpp"
#include "lix/Scene/World.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

struct GLFWwindow;

namespace lix {

class Editor {
public:
    int run();

private:
    enum class Mode { Edit, Play };

    bool init();
    void shutdown();
    void frame();

    // Panels
    void drawMenuBar();
    void drawHierarchy();
    void drawInspector();
    void drawViewport();
    void drawConsole();
    void drawEnvironment();
    void drawStats();

    // Helpers
    void newScene();
    void setDefaultScene();
    bool saveScene(const std::string& path);
    bool openScene(const std::string& path);
    void startPlay();
    void stopPlay();
    Entity createEntityAt(const std::string& name, const glm::vec3& pos);
    void deleteSelected();
    void pickEntity(const glm::vec2& ndc);
    void drawGizmo();
    void focusCameraOnSelected();
    void dropToGround(Entity e);

    Window m_window;
    Renderer m_renderer;
    Camera m_camera;
    World m_world;
    PhysicsWorld m_physics;

    Mode m_mode = Mode::Edit;
    World m_playWorld;      // copy used while playing
    World m_editBackup;     // edit snapshot restored on stop

    Entity m_selected = 0;
    int m_gizmoOperation = 0; // 0 translate, 1 rotate, 2 scale
    bool m_snap = false;
    float m_snapTranslate = 0.5f;
    float m_snapRotate = 15.0f;
    float m_snapScale = 0.1f;

    bool m_running = false;
    bool m_viewportFocused = false;
    bool m_viewportHovered = false;
    glm::vec2 m_viewportSize{1280.0f, 720.0f};
    glm::vec2 m_viewportPos{0.0f};
    float m_cameraSpeed = 12.0f;

    std::string m_scenePath;
    bool m_openPopup = false;
    bool m_savePopup = false;
    bool m_objPopup = false;
    char m_fileBuffer[512] = "scenes/ma-scene.lix.json";
    bool m_showDemo = false;

    float m_lastTime = 0.0f;
    float m_playTime = 0.0f;
};

} // namespace lix
