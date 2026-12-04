#include "lix/Core/Window.hpp"
#include "lix/Core/Log.hpp"

namespace lix {

bool Window::initGlfw() {
    if (!glfwInit()) {
        LIX_ERROR("Impossible d'initialiser GLFW");
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 0);
#ifdef __APPLE__
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_TRUE);
#endif
    return true;
}

void Window::shutdownGlfw() { glfwTerminate(); }

Window::~Window() { destroy(); }

bool Window::create(const WindowDesc& desc) {
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    if (desc.maximized && mode) {
        int w = desc.width, h = desc.height;
        if (w > mode->width) w = mode->width;
        if (h > mode->height) h = mode->height;
        glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
        m_handle = glfwCreateWindow(w, h, desc.title.c_str(), nullptr, nullptr);
    } else {
        m_handle = glfwCreateWindow(desc.width, desc.height, desc.title.c_str(), nullptr, nullptr);
    }
    if (!m_handle) {
        LIX_ERROR("Impossible de creer la fenetre");
        return false;
    }
    glfwSetWindowUserPointer(m_handle, this);
    glfwSetFramebufferSizeCallback(m_handle, resizeCallback);
    return true;
}

void Window::destroy() {
    if (m_handle) {
        glfwDestroyWindow(m_handle);
        m_handle = nullptr;
    }
}

void Window::resizeCallback(GLFWwindow* w, int width, int height) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (self && self->onResize) self->onResize(width, height);
}

int Window::width() const { int w, h; glfwGetWindowSize(m_handle, &w, &h); return w; }
int Window::height() const { int w, h; glfwGetWindowSize(m_handle, &w, &h); return h; }
int Window::framebufferWidth() const { int w, h; glfwGetFramebufferSize(m_handle, &w, &h); return w; }
int Window::framebufferHeight() const { int w, h; glfwGetFramebufferSize(m_handle, &w, &h); return h; }

float Window::contentScale() const {
    float xs = 1.0f, ys = 1.0f;
    glfwGetWindowContentScale(m_handle, &xs, &ys);
    return xs;
}

} // namespace lix
