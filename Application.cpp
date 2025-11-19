#include "Application.hpp"

// 包含项目内部的头文件
#include "../platform/Window.hpp"
#include "../platform/WindowGLFW.hpp"
#include "../rendering/OpenGLRenderer.hpp"
#include "../system/SolarSystem.hpp"
#include "../system/TimeController.hpp"
#include "../camera/Camera.hpp"
#include "../platform/InputHandler.hpp"

// 包含标准库和第三方库的头文件
#include <chrono>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <limits>

// 构造函数和析构函数
Application::Application() {}
Application::~Application() {}

// 初始化应用程序
bool Application::initialize() {
    // 1. 创建窗口
    m_window = std::make_unique<WindowGLFW>();
    if (!m_window->create(1280, 720, "太阳系桌面原型")) {
        std::cerr << "错误：创建窗口失败\n";
        return false;
    }

    // 2. 设置输入处理器，将GLFW的输入事件转发到InputHandler单例
    InputHandler::setup(static_cast<GLFWwindow*>(glfwGetCurrentContext()));

    // 3. 初始化渲染器
    m_renderer = std::make_unique<OpenGLRenderer>();
    if (!m_renderer->initialize()) {
        std::cerr << "错误：初始化渲染器失败\n";
        return false;
    }

    // 4. 创建太阳系和时间控制器
    m_solar = std::make_unique<SolarSystem>();
    m_solar->createDefaultSystem(); // 创建默认的太阳系场景

    m_timeCtrl = std::make_unique<TimeController>();
    m_timeCtrl->setTimeScale(1.0); // 时间流逝速度设为1.0

    // 5. 创建相机
    m_camera = std::make_unique<Camera>(1280, 720);
    m_camera->setDistance(80.0f); // 设置一个适合观察的初始距离

    // 6. 绑定输入回调到相机控制
    // 使用lambda表达式捕获this指针，以便在回调中访问Application的成员
    InputHandler::instance().setMouseMoveCallback([this](double x, double y) {
        if (m_camera) m_camera->onMouseMove(x, y);
    });

    InputHandler::instance().setMouseButtonCallback([this](int button, int action, int mods) {
        if (m_camera) m_camera->onMouseButton(button, action);
    });

    InputHandler::instance().setScrollCallback([this](double sx, double sy) {
        if (m_camera) m_camera->onMouseScroll(sy);
    });

    // 7. 绑定键盘快捷键
    InputHandler::instance().setKeyCallback([this](int key, int scancode, int action, int mods) {
        if (!m_camera) return;
        
        // 将GLFW的按键事件转换为相机系统可识别的格式
        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            m_camera->onKey(key, 1); // 1 代表按下或重复
        } else if (action == GLFW_RELEASE) {
            m_camera->onKey(key, 0); // 0 代表释放
        }
        
        // 处理自定义的特殊功能键
        if (action == GLFW_PRESS) {
            switch (key) {
                case GLFW_KEY_R: // 按 'R' 重置相机
                    m_camera->setFocus(glm::dvec3(0.0, 0.0, 0.0)); // 焦点回到原点
                    if (m_solar) {
                        // 根据当前显示模式设置合适的相机距离
                        if (m_solar->getDisplayMode() == DisplayMode::REALISTIC) {
                            m_camera->setDistance(300.0f);
                        } else {
                            m_camera->setDistance(80.0f);
                        }
                    }
                    break;
                case GLFW_KEY_M: // 按 'M' 切换显示模式
                    if (m_solar) {
                        DisplayMode newMode = (m_solar->getDisplayMode() == DisplayMode::SPACE_ENGINE) ? 
                            DisplayMode::REALISTIC : DisplayMode::SPACE_ENGINE;
                        m_solar->setDisplayMode(newMode);
                        
                        // 根据新模式调整相机距离
                        if (m_camera) {
                            if (newMode == DisplayMode::REALISTIC) {
                                m_camera->setDistance(300.0f);
                                std::cout << "[系统] 切换到真实比例模式，相机距离: 300.0" << std::endl;
                            } else {
                                m_camera->setDistance(80.0f);
                                std::cout << "[系统] 切换到压缩比例模式，相机距离: 80.0" << std::endl;
                            }
                        }
                    }
                    break;
                case GLFW_KEY_SPACE: // 按空格键暂停/继续时间
                    if (m_timeCtrl) {
                        m_timeCtrl->setTimeScale(m_timeCtrl->getTimeScale() > 0.1 ? 0.0 : 1.0);
                    }
                    break;
                case GLFW_KEY_F: // 按 'F' 飞向默认目标（太阳）
                    if (m_solar && m_camera && m_timeCtrl) {
                        auto planets = m_solar->getPlanets();
                        if (!planets.empty()) {
                            auto planet = planets[0]; // 默认飞向列表中的第一个天体（太阳）
                            double simTime = m_timeCtrl->getSimTime();
                            glm::dvec3 planetPos = planet->getPosition(simTime); // 获取正确的世界坐标
                            double planetRadius = planet->getRadius();
                            
                            // 计算一个合适的飞向距离（4倍天体半径）
                            double flyDistance = std::max(planetRadius * 4.0, m_camera->minDistance);
                            flyDistance = std::min(flyDistance, m_camera->maxDistance);
                            
                            m_camera->flyTo(planetPos, flyDistance, 2.0); // 2秒飞行时间
                            std::cout << "[相机] 正在飞向 " << planet->getName() 
                                      << "，目标距离 " << flyDistance << std::endl;
                        }
                    }
                    break;
                case GLFW_KEY_T: // 按 'T' 切换跟随模式
                    if (m_solar && m_camera && m_timeCtrl) {
                        if (m_camera->isFollowing()) {
                            m_camera->clearFollowTarget(); // 如果已在跟随，则取消
                            std::cout << "[相机] 跟随模式已取消" << std::endl;
                        } else {
                            auto planets = m_solar->getPlanets();
                            if (!planets.empty()) {
                                auto planet = planets[0]; // 默认跟随太阳
                                m_camera->setFollowTarget(planet);
                                
                                // 飞向目标并开始跟随
                                double simTime = m_timeCtrl->getSimTime();
                                glm::dvec3 planetPos = planet->getPosition(simTime);
                                double planetRadius = planet->getRadius();
                                double flyDistance = std::max(planetRadius * 4.0, m_camera->minDistance);
                                flyDistance = std::min(flyDistance, m_camera->maxDistance);
                                
                                m_camera->flyTo(planetPos, flyDistance, 2.0);
                                std::cout << "[相机] 正在飞向并跟随: " << planet->getName() << std::endl;
                            }
                        }
                    }
                    break;
            }
        }
    });

    // 8. 设置屏幕拾取逻辑
    // 定义一个辅助函数用于从屏幕坐标拾取天体
    auto pickPlanet = [this](double mouseX, double mouseY) -> std::shared_ptr<Planet> {
        if (!m_solar || !m_camera || !m_timeCtrl) return nullptr;
        
        glm::dvec3 rayDir = m_camera->worldRayFromScreen(mouseX, mouseY); // 从屏幕坐标计算世界射线
        glm::dvec3 rayOrigin = m_camera->getPosition();
        
        std::shared_ptr<Planet> selectedPlanet = nullptr;
        double minDistance = std::numeric_limits<double>::max();
        double simTime = m_timeCtrl->getSimTime();
        
        // 遍历所有天体进行射线-球体相交检测
        for (auto& planet : m_solar->getPlanets()) {
            glm::dvec3 planetPos = planet->getPosition(simTime); // 获取正确的世界坐标
            double planetRadius = planet->getRadius();
            
            glm::dvec3 oc = rayOrigin - planetPos;
            double a = glm::dot(rayDir, rayDir);
            double b = 2.0 * glm::dot(oc, rayDir);
            double c = glm::dot(oc, oc) - planetRadius * planetRadius;
            double discriminant = b * b - 4 * a * c;
            
            if (discriminant >= 0) { // 如果射线与球体相交
                double distance = (-b - sqrt(discriminant)) / (2.0 * a);
                if (distance > 0 && distance < minDistance) {
                    minDistance = distance;
                    selectedPlanet = planet;
                }
            }
        }
        return selectedPlanet;
    };

    // 9. 扩展鼠标点击回调，以支持双击飞行和右键聚焦
    InputHandler::instance().setMouseButtonCallback([this, pickPlanet](int button, int action, int mods) {
        if (m_camera) m_camera->onMouseButton(button, action);
        
        // 处理鼠标左键双击 -> 飞向目标
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            static double lastClickTime = 0.0;
            double currentTime = glfwGetTime();
            
            if (currentTime - lastClickTime < 0.3) { // 300毫秒内双击
                double mouseX, mouseY;
                glfwGetCursorPos(static_cast<GLFWwindow*>(glfwGetCurrentContext()), &mouseX, &mouseY);
                
                auto selectedPlanet = pickPlanet(mouseX, mouseY);
                if (selectedPlanet) {
                    double simTime = m_timeCtrl->getSimTime();
                    glm::dvec3 planetPos = selectedPlanet->getPosition(simTime);
                    double planetRadius = selectedPlanet->getRadius();
                    
                    double flyDistance = std::max(planetRadius * 4.0, m_camera->minDistance);
                    flyDistance = std::min(flyDistance, m_camera->maxDistance);
                    
                    m_camera->flyTo(planetPos, flyDistance, 2.0);
                    std::cout << "[相机] 正在飞向 " << selectedPlanet->getName() 
                              << "，目标距离 " << flyDistance << std::endl;
                }
                lastClickTime = 0.0; // 重置双击计时
            } else {
                lastClickTime = currentTime;
            }
        }
        
        // 处理鼠标右键单击 -> 设置焦点
        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
            double mouseX, mouseY;
            glfwGetCursorPos(static_cast<GLFWwindow*>(glfwGetCurrentContext()), &mouseX, &mouseY);
            
            auto selectedPlanet = pickPlanet(mouseX, mouseY);
            if (selectedPlanet) {
                double simTime = m_timeCtrl->getSimTime();
                glm::dvec3 planetPos = selectedPlanet->getPosition(simTime);
                double planetRadius = selectedPlanet->getRadius();
                
                m_camera->setFocus(planetPos, planetRadius); // 设置焦点，但不立即飞行
                std::cout << "[相机] 焦点已设置为 " << selectedPlanet->getName() << std::endl;
            }
        }
    });

    m_running = true;
    return true;
}

// 应用程序主循环
void Application::run() {
    using clock = std::chrono::high_resolution_clock;
    auto prev = clock::now();

    while (!m_window->shouldClose() && m_running) {
        // 计算时间差 (delta time)
        auto now = clock::now();
        std::chrono::duration<double> dt = now - prev;
        prev = now;
        double delta = dt.count();

        // 轮询并处理输入事件
        m_window->pollEvents();

        // 更新相机状态（平滑插值等）
        if (m_camera) {
            m_camera->update(delta);
            
            // 从相机获取视图和投影矩阵
            glm::dmat4 view = m_camera->viewMatrix();
            glm::dmat4 proj = m_camera->projMatrix();
            
            // 现在渲染器原生支持双精度，直接传递
            m_renderer->setViewMatrix(view);
            m_renderer->setProjectionMatrix(proj);
        }

        // 更新模拟时间
        m_timeCtrl->update(delta);
        double simTime = m_timeCtrl->getSimTime();

        // 渲染一帧
        m_renderer->beginFrame();
        m_renderer->renderAll(m_solar->getPlanets(), simTime);
        m_renderer->endFrame();

        // 交换前后缓冲区，显示渲染结果
        m_window->swapBuffers();
    }
}

// 关闭并清理应用程序资源
void Application::shutdown() {
    if (m_renderer) m_renderer->shutdown();
    if (m_window) m_window->destroy();
}
