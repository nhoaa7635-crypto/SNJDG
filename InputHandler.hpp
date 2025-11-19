#pragma once
#include <functional>
#include <GLFW/glfw3.h>

class InputHandler {
public:
    using MouseMoveFn = std::function<void(double,double)>;
    using MouseButtonFn = std::function<void(int,int,int)>;
    using ScrollFn = std::function<void(double,double)>;
    using KeyFn = std::function<void(int,int,int,int)>;

    static void setup(GLFWwindow* window) {
        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double xpos, double ypos){
            InputHandler::instance().onMouseMove(xpos, ypos);
        });
        glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int mods){
            InputHandler::instance().onMouseButton(button, action, mods);
        });
        glfwSetScrollCallback(window, [](GLFWwindow* w, double sx, double sy){
            InputHandler::instance().onScroll(sx, sy);
        });
        glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int scancode, int action, int mods){
            InputHandler::instance().onKey(key, scancode, action, mods);
        });
    }

    static InputHandler& instance() {
        static InputHandler h;
        return h;
    }

    void setMouseMoveCallback(MouseMoveFn f) { mouseMove = f; }
    void setMouseButtonCallback(MouseButtonFn f) { mouseButton = f; }
    void setScrollCallback(ScrollFn f) { scroll = f; }
    void setKeyCallback(KeyFn f) { key = f; }

    // internal handlers called by GLFW wrapper above
    void onMouseMove(double x, double y) {
        if (mouseMove) mouseMove(x,y);
    }
    void onMouseButton(int b, int a, int m) {
        if (mouseButton) mouseButton(b,a,m);
    }
    void onScroll(double sx, double sy) {
        if (scroll) scroll(sx,sy);
    }
    void onKey(int keyCode, int scancode, int action, int mods) {
        if (key) key(keyCode, scancode, action, mods);
    }
private:
    InputHandler() {}
    MouseMoveFn mouseMove;
    MouseButtonFn mouseButton;
    ScrollFn scroll;
    KeyFn key;
};
