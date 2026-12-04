#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <functional>
#include <string>

namespace lix {

struct WindowDesc {
    int width = 1600;
    int height = 900;
    std::string title = "LixEngine";
    bool maximized = true;
    bool resizable = true;
};

class Window {
public:
    static bool initGlfw();
    static void shutdownGlfw();

    Window() = default;
    ~Window();

    bool create(const WindowDesc& desc);
    void destroy();

    void makeContextCurrent() const { glfwMakeContextCurrent(m_handle); }
    void swapBuffers() const { glfwSwapBuffers(m_handle); }
    void pollEvents() const { glfwPollEvents(); }
    bool shouldClose() const { return glfwWindowShouldClose(m_handle); }
    void requestClose() { glfwSetWindowShouldClose(m_handle, GLFW_TRUE); }

    GLFWwindow* handle() const { return m_handle; }
    int width() const;
    int height() const;
    int framebufferWidth() const;
    int framebufferHeight() const;
    float contentScale() const;

    void setTitle(const std::string& title) { glfwSetWindowTitle(m_handle, title.c_str()); }
    void setVSync(bool vsync) { glfwSwapInterval(vsync ? 1 : 0); }

    std::function<void(int, int)> onResize;

private:
    static void resizeCallback(GLFWwindow* w, int width, int height);

    GLFWwindow* m_handle = nullptr;
};

} // namespace lix
