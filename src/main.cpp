#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "viazel/ControlPanel.hpp"
#include "viazel/SolarRenderer.hpp"
#include "viazel/SolarSystem.hpp"
#include "viazel/Types.hpp"

#include <algorithm>
#include <iostream>

int main() {
    if (glfwInit() == GLFW_FALSE) {
        std::cerr << "Impossible d'initialiser GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        viazel::kInitialWindowWidth, viazel::kInitialWindowHeight,
        "Gravitation newtonienne | Systeme solaire", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Impossible de creer la fenetre OpenGL.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Impossible d'initialiser GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    viazel::setupStyle();
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true) ||
        !ImGui_ImplOpenGL3_Init("#version 410")) {
        std::cerr << "Impossible d'initialiser les backends ImGui.\n";
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    viazel::SolarSystem system;
    viazel::SolarRenderer renderer;
    double previousTime = glfwGetTime();

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwPollEvents();
        const double currentTime = glfwGetTime();
        const double deltaTime = std::clamp(currentTime - previousTime, 0.0, 0.05);
        previousTime = currentTime;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
        viazel::handleKeyboardShortcuts(system);
        renderer.handleCanvasInput(system, displaySize);
        system.update(deltaTime);
        renderer.draw(system, displaySize, currentTime);
        viazel::drawControls(system);
        ImGui::Render();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.02F, 0.035F, 0.08F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
