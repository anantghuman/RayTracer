cmake_minimum_required(VERSION 3.16)
project(graphics_final CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
endif()

include(FetchContent)

find_package(OpenGL REQUIRED)
find_package(glfw3 QUIET)
find_package(glm QUIET)

if(NOT glfw3_FOUND)
    FetchContent_Declare(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(glfw)
endif()

if(NOT glm_FOUND)
    FetchContent_Declare(glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1)
    FetchContent_MakeAvailable(glm)
endif()

FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master)
FetchContent_MakeAvailable(stb)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

set(SRC_ROOT ${CMAKE_CURRENT_LIST_DIR}/src)

file(GLOB_RECURSE RT_SOURCES
    ${SRC_ROOT}/*.cpp
    ${SRC_ROOT}/*.h)

add_executable(ray ${RT_SOURCES})

target_include_directories(ray PRIVATE
    ${SRC_ROOT}
    ${SRC_ROOT}/libs
    ${stb_SOURCE_DIR})

target_compile_definitions(ray PRIVATE GLM_ENABLE_EXPERIMENTAL)

target_link_libraries(ray PRIVATE
    imgui
    glfw
    glm::glm
    OpenGL::GL)

if(APPLE)
    target_link_libraries(ray PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo")
endif()

if(NOT WIN32)
    target_compile_options(ray PRIVATE -Wall -Wextra -Wno-unknown-pragmas)
endif()
