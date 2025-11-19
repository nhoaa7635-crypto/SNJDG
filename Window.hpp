#pragma once

class Window {
public:
    virtual ~Window() = default;
    virtual bool create(int width, int height, const char* title) = 0;
    virtual void pollEvents() = 0;
    virtual bool shouldClose() const = 0;
    virtual void swapBuffers() = 0;
    virtual void destroy() = 0;
    virtual void setTitle(const char* title) = 0;
};
