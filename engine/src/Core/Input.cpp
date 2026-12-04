#include "lix/Core/Input.hpp"

namespace lix {

void Input::attach(GLFWwindow* window) {
    auto& in = instance();
    in.m_window = window;
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetCursorEnterCallback(window, cursorEnterCallback);
}

void Input::detach(GLFWwindow* window) {
    auto& in = instance();
    if (in.m_window != window) return;
    glfwSetKeyCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, nullptr);
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetScrollCallback(window, nullptr);
    glfwSetCursorEnterCallback(window, nullptr);
    in.m_window = nullptr;
}

void Input::newFrame() {
    auto& in = instance();
    for (int i = 0; i <= GLFW_KEY_LAST; ++i) {
        in.m_keysPressed[i] = false;
        in.m_keysReleased[i] = false;
    }
    for (int i = 0; i <= GLFW_MOUSE_BUTTON_LAST; ++i) {
        in.m_mousePressed[i] = false;
        in.m_mouseReleased[i] = false;
    }
    in.m_scrollDelta = glm::vec2(0.0f);
}

void Input::setMouseCapture(bool capture) {
    auto& in = instance();
    if (!in.m_window || in.m_captured == capture) return;
    in.m_captured = capture;
    glfwSetInputMode(in.m_window, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    in.m_firstMouse = true;
}

void Input::keyCallback(GLFWwindow*, int key, int, int action, int) {
    if (key < 0 || key > GLFW_KEY_LAST) return;
    auto& in = instance();
    if (action == GLFW_PRESS)   { in.m_keys[key] = true;  in.m_keysPressed[key] = true; }
    if (action == GLFW_RELEASE) { in.m_keys[key] = false; in.m_keysReleased[key] = true; }
}

void Input::mouseButtonCallback(GLFWwindow*, int button, int action, int) {
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return;
    auto& in = instance();
    if (action == GLFW_PRESS)   { in.m_mouse[button] = true;  in.m_mousePressed[button] = true; }
    if (action == GLFW_RELEASE) { in.m_mouse[button] = false; in.m_mouseReleased[button] = true; }
}

void Input::cursorPosCallback(GLFWwindow*, double x, double y) {
    auto& in = instance();
    glm::vec2 pos(static_cast<float>(x), static_cast<float>(y));
    if (in.m_firstMouse) {
        in.m_lastMousePos = pos;
        in.m_firstMouse = false;
    }
    in.m_mouseDelta += pos - in.m_lastMousePos;
    in.m_lastMousePos = pos;
    in.m_mousePos = pos;
}

void Input::scrollCallback(GLFWwindow*, double dx, double dy) {
    auto& in = instance();
    in.m_scrollDelta += glm::vec2(static_cast<float>(dx), static_cast<float>(dy));
}

void Input::cursorEnterCallback(GLFWwindow*, int entered) {
    instance().m_mouseInWindow = entered == GLFW_TRUE;
}

} // namespace lix
