cmake_minimum_required(VERSION 4.2)

project(learn LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies
find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm CONFIG REQUIRED)

# ImGui
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(imgui PUBLIC
    glfw
    OpenGL::GL
)

# Core simulation library (headless, testable without OpenGL/ImGui)
add_library(viazel_core STATIC
    src/SolarSystem.cpp
)

target_include_directories(viazel_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(viazel_core PUBLIC
    glm::glm
)

# Application
add_executable(learn
    src/main.cpp
    src/SolarRenderer.cpp
    src/ControlPanel.cpp
    src/glad.c
)

target_include_directories(learn PRIVATE
    include
)

target_link_libraries(learn PRIVATE
    viazel_core
    imgui
    glm::glm
)

# Compiler warnings for project targets
foreach(target_name IN ITEMS viazel_core learn)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

# Tests
include(CTest)
if(BUILD_TESTING)
    add_executable(viazel_tests
        tests/SolarSystemTests.cpp
    )
    target_link_libraries(viazel_tests PRIVATE
        viazel_core
    )
    if(MSVC)
        target_compile_options(viazel_tests PRIVATE /W4)
    else()
        target_compile_options(viazel_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME SolarSystemTests COMMAND viazel_tests)
endif()
