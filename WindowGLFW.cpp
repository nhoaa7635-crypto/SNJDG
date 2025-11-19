#include "WindowGLFW.hpp"
#include <GLFW/glfw3.h>
#include <iostream>

// -------------------- 静态回调转发实现 --------------------
// 这些静态函数通过 glfwGetWindowUserPointer 得到 WindowGLFW*，然后调用实例回调

static void glfwKeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    void* ptr = glfwGetWindowUserPointer(window);
    if (!ptr) return;
    WindowGLFW* self = static_cast<WindowGLFW*>(ptr);
    // 若无接口，静默忽略
}

static void glfwCursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    void* ptr = glfwGetWindowUserPointer(window);
    if (!ptr) return;
    WindowGLFW* self = static_cast<WindowGLFW*>(ptr);
}

static void glfwMouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    void* ptr = glfwGetWindowUserPointer(window);
    if (!ptr) return;
    WindowGLFW* self = static_cast<WindowGLFW*>(ptr);
}

static void glfwScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    void* ptr = glfwGetWindowUserPointer(window);
    if (!ptr) return;
    WindowGLFW* self = static_cast<WindowGLFW*>(ptr);
}

static void glfwFramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    void* ptr = glfwGetWindowUserPointer(window);
    if (!ptr) return;
    WindowGLFW* self = static_cast<WindowGLFW*>(ptr);
    glViewport(0, 0, width, height);
}

/* 保持类名 WindowGLFW，与头文件一致，不改变运行逻辑 */
 // -------------------- WindowGLFW 方法实现 --------------------

WindowGLFW::WindowGLFW() : m_window(nullptr) {}

WindowGLFW::~WindowGLFW() {
    destroy();
}

bool WindowGLFW::create(int width, int height, const char* title) {
    if (!glfwInit()) {
        std::cerr << "[EWindowGLFW] glfwInit() failed\n";
        return false;
    }

    // 要求 OpenGL core profile 4.5（如需兼容性可改）
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef _DEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    m_window = glfwCreateWindow(width, height, title ? title : "EWindowGLFW", nullptr, nullptr);
    if (!m_window) {
        std::cerr << "[EWindowGLFW] glfwCreateWindow() failed\n";
        glfwTerminate();
        return false;
    }

    // 将 this 指针设置为 window 用户指针，方便静态回调转发
    glfwSetWindowUserPointer(m_window, this);

    // 设置默认静态回调以转发到实例（用户可通过 setXxxCallback 覆盖行为）
    glfwSetKeyCallback(m_window, glfwKeyCallback);
    glfwSetCursorPosCallback(m_window, glfwCursorPosCallback);
    glfwSetMouseButtonCallback(m_window, glfwMouseButtonCallback);
    glfwSetScrollCallback(m_window, glfwScrollCallback);
    glfwSetFramebufferSizeCallback(m_window, glfwFramebufferSizeCallback);

    // Make context current for this thread
    glfwMakeContextCurrent(m_window);

    // 默认启用 VSync
    glfwSwapInterval(1);

    return true;
}

void WindowGLFW::pollEvents() {
    glfwPollEvents();
}

bool WindowGLFW::shouldClose() const {
    if (!m_window) return true;
    return glfwWindowShouldClose(m_window) != 0;
}

void WindowGLFW::swapBuffers() {
    if (m_window) glfwSwapBuffers(m_window);
}

void WindowGLFW::setTitle(const char* title) {
    if (m_window && title) {
        glfwSetWindowTitle(m_window, title);
    }
}

void WindowGLFW::destroy() {
    if (m_window) {
        // 清空回调与 user pointer
        glfwSetKeyCallback(m_window, nullptr);
        glfwSetCursorPosCallback(m_window, nullptr);
        glfwSetMouseButtonCallback(m_window, nullptr);
        glfwSetScrollCallback(m_window, nullptr);
        glfwSetFramebufferSizeCallback(m_window, nullptr);
        glfwSetWindowUserPointer(m_window, nullptr);

        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    // Terminate GLFW only if no other windows/contexts are expected.
    // In this simple app we terminate; if your app creates multiple windows, move termination elsewhere.
    glfwTerminate();
}

// -------------------- 回调注册器 --------------------

/* 保持接口与头文件一致，确保类型别名在 WindowGLFW.hpp 中声明 */
/* 头文件无这些接口，移除实现以保持一致 */





/* 头文件未声明 setVSync，移除实现；在 create() 中直接使用 glfwSwapInterval 控制 VSync */
