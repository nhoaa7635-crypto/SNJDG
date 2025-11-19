#pragma once
// EWindowGLFW.hpp
// 基于 GLFW 的 Window 封装头（Windows 桌面）
// 与 Window 抽象配合使用（继承自 Window）

#include "Window.hpp"      // 你的抽象 Window 接口
#include <functional>
#include <string>

// 前向声明 GLFW 类型（避免直接包含 glfw3.h 到头文件，减少编译依赖）
struct GLFWwindow;

class WindowGLFW : public Window {
public:
    using KeyCallbackFn = std::function<void(int key, int scancode, int action, int mods)>;
    using MouseMoveFn   = std::function<void(double xpos, double ypos)>;
    using MouseBtnFn    = std::function<void(int button, int action, int mods)>;
    using ScrollFn      = std::function<void(double xoffset, double yoffset)>;
    using ResizeFn      = std::function<void(int width, int height)>;

    WindowGLFW();
    virtual ~WindowGLFW();

    // 创建窗口（宽、高、标题）
    // 返回 true 表示成功（GLFW 初始化 + 窗口创建成功）
    bool create(int width, int height, const char* title) override;

    // 轮询事件（调用 glfwPollEvents）
    void pollEvents() override;

    // 窗口是否应该关闭（glfwWindowShouldClose）
    bool shouldClose() const override;

    // 交换前后缓冲区（glfwSwapBuffers）
    void swapBuffers() override;

    // 销毁窗口并释放 glfw（glfwDestroyWindow + glfwTerminate）
    void destroy() override;

    // 设置窗口标题
    void setTitle(const char* title) override;

    // 访问原生 GLFW 窗口指针（用于注册回调或其他低层 API）
    GLFWwindow* getNativeWindow() const { return m_window; }

    // 设置/注册输入回调（会在内部注册到 GLFW）
    void setKeyCallback(KeyCallbackFn cb);
    void setMouseMoveCallback(MouseMoveFn cb);
    void setMouseButtonCallback(MouseBtnFn cb);
    void setScrollCallback(ScrollFn cb);
    void setResizeCallback(ResizeFn cb);

    // 启用或禁用垂直同步（0 = off, 1 = on）
    void setVSync(int enabled);

private:
    GLFWwindow* m_window = nullptr;

    // 存储的回调函数对象
    KeyCallbackFn    m_keyCallback;
    MouseMoveFn      m_mouseMoveCallback;
    MouseBtnFn       m_mouseBtnCallback;
    ScrollFn         m_scrollCallback;
    ResizeFn         m_resizeCallback;

    // 禁止拷贝
    WindowGLFW(const WindowGLFW&) = delete;
    WindowGLFW& operator=(const WindowGLFW&) = delete;
};
