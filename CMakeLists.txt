cmake_minimum_required(VERSION 3.20)
project(SolarSystemDesktop VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 推荐使用 vcpkg；如使用 vcpkg，请在配置 CMake 时加入 -DCMAKE_TOOLCHAIN_FILE=path\to\vcpkg.cmake
# 例如:
# cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows

# 源文件
file(GLOB SRC_FILES
    src/core/*.cpp
    src/platform/*.cpp
    src/rendering/*.cpp
    src/resources/*.cpp
    src/geometry/*.hpp
    src/entities/*.cpp
    src/physics/*.hpp
    src/system/*.cpp
    src/camera/*.cpp
    third_party/*.cpp
)

set(SRC
    src/main.cpp
    ${SRC_FILES}
)

add_executable(SolarSystemDesktop ${SRC})

# 包含路径
target_include_directories(SolarSystemDesktop PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/..
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

# 使用 vcpkg 管理依赖时，下面包能被找到 (glfw3, glad, glm)
find_package(glfw3 CONFIG REQUIRED) # vcpkg: glfw3
find_package(glad CONFIG REQUIRED)   # vcpkg: glad
find_package(glm CONFIG REQUIRED)    # vcpkg: glm

target_link_libraries(SolarSystemDesktop PRIVATE glfw glad::glad glm::glm)

# Windows 链接 OpenGL
if (WIN32)
    find_package(OpenGL REQUIRED)
    target_link_libraries(SolarSystemDesktop PRIVATE OpenGL::GL)
endif()

# 定义资源目录宏（运行时查找 shader/texture）
target_compile_definitions(SolarSystemDesktop PRIVATE 
    ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
    SHADERS_DIR="${CMAKE_SOURCE_DIR}/shaders"
)

# Windows 调试配置
if (WIN32 AND MSVC)
    # 添加 /utf-8 选项，告诉编译器源文件是 UTF-8 编码
    target_compile_options(SolarSystemDesktop PRIVATE /utf-8)

    # 在 Debug 模式下启用调试符号和 OpenGL 调试上下文
    target_compile_options(SolarSystemDesktop PRIVATE 
        $<$<CONFIG:Debug>:/Zi /Od>
        $<$<CONFIG:Release>:/O2>
    )
    target_compile_definitions(SolarSystemDesktop PRIVATE 
        $<$<CONFIG:Debug>:_DEBUG>
    )
    # 设置运行时库以匹配 vcpkg 工具链
    target_compile_options(SolarSystemDesktop PRIVATE 
        $<$<CONFIG:Debug>:/MDd>
        $<$<CONFIG:Release>:/MD>
    )
endif()

# ---- 资源自动复制（POST_BUILD） ----
# 将项目根的 shaders/ 和 assets/ 目录复制到可执行文件所在目录

if (TARGET SolarSystemDesktop)
    # 源资源目录（项目根）
    set(SHADERS_SRC "${CMAKE_SOURCE_DIR}/shaders")
    set(ASSETS_SRC  "${CMAKE_SOURCE_DIR}/assets")

    add_custom_command(TARGET SolarSystemDesktop POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Copying resource folders to output directory..."
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${SHADERS_SRC}" "$<TARGET_FILE_DIR:SolarSystemDesktop>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_SRC}"  "$<TARGET_FILE_DIR:SolarSystemDesktop>/assets"
    )
endif()
# ---- 资源自动复制结束 ----
