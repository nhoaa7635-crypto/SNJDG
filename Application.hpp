#pragma once

#include <memory>

// 前向声明（避免不必要的头回传）
class Window;
class Renderer;

#include "../system/SolarSystem.hpp"
#include "../system/TimeController.hpp"
#include "../camera/Camera.hpp"

/*
 Application - 程序主类
 负责：窗口、渲染器、太阳系、时间控制、相机与输入回调的生命周期管理
*/
class Application {
public:
    Application();
    ~Application();

    // 初始化所有子系统（窗口、渲染、solar system 等）
    bool initialize();

    // 主循环（阻塞直到窗口关闭）
    void run();

    // 清理资源
    void shutdown();

private:
    // 核心模块（使用 unique_ptr 管理）
    std::unique_ptr<Window> m_window;
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<SolarSystem> m_solar;
    std::unique_ptr<TimeController> m_timeCtrl;
    std::unique_ptr<Camera> m_camera;

    bool m_running = false;

    // --------- 新增：持久化输入状态（防止 lambda 悬空捕获） ----------
    // 这些状态在回调中使用，必须与 Application 同步生命周期
    double m_lastX = 0.0;
    double m_lastY = 0.0;
    bool   m_dragging = false;
    bool   m_firstMouse = true;
    // -------------------------------------------------------------------
};
