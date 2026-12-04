#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

namespace lix {

// Global input state, refreshed once per frame from GLFW callbacks.
class Input {
public:
    static void attach(GLFWwindow* window);
    static void detach(GLFWwindow* window);
    static void newFrame(); // call after glfwPollEvents, once per frame

    static bool keyDown(int key)     { return instance().m_keys[key]; }
    static bool keyPressed(int key)  { return instance().m_keysPressed[key]; }
    static bool keyReleased(int key) { return instance().m_keysReleased[key]; }

    static bool mouseDown(int button)     { return instance().m_mouse[button]; }
    static bool mousePressed(int button)  { return instance().m_mousePressed[button]; }
    static bool mouseReleased(int button) { return instance().m_mouseReleased[button]; }

    static glm::vec2 mousePosition()     { return instance().m_mousePos; }
    static glm::vec2 mouseDelta()        { return instance().m_mouseDelta; }
    static glm::vec2 scrollDelta()       { return instance().m_scrollDelta; }
    static bool mouseInWindow()          { return instance().m_mouseInWindow; }
    static void setMouseCapture(bool capture);
    static bool mouseCaptured()          { return instance().m_captured; }

private:
    static Input& instance() { static Input s; return s; }

    static void keyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* w, double x, double y);
    static void scrollCallback(GLFWwindow* w, double dx, double dy);
    static void cursorEnterCallback(GLFWwindow* w, int entered);

    bool m_keys[GLFW_KEY_LAST + 1] = {};
    bool m_keysPressed[GLFW_KEY_LAST + 1] = {};
    bool m_keysReleased[GLFW_KEY_LAST + 1] = {};
    bool m_mouse[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    bool m_mousePressed[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    bool m_mouseReleased[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    glm::vec2 m_mousePos{0.0f};
    glm::vec2 m_mouseDelta{0.0f};
    glm::vec2 m_scrollDelta{0.0f};
    glm::vec2 m_lastMousePos{0.0f};
    bool m_firstMouse = true;
    bool m_mouseInWindow = false;
    bool m_captured = false;
    GLFWwindow* m_window = nullptr;
};

} // namespace lix
