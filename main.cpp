#include "core/Application.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 设置控制台输出为 UTF-8，以正确显示中文字符
    SetConsoleOutputCP(CP_UTF8);
#endif
    Application app;
    if (!app.initialize()) {
        std::cerr << "初始化失败\n";
        return -1;
    }
    app.run();
    app.shutdown();
    return 0;
}
