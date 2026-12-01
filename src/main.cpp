#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int initialWidth = 1440;
constexpr int initialHeight = 900;
constexpr double pi = 3.14159265358979323846;
constexpr double gravitationalConstant = 4.0 * pi * pi;
constexpr double secondsPerDay = 86400.0;
constexpr double secondsPerYear = 365.256363004 * secondsPerDay;
constexpr double kilometersPerAuPerYear = 4.74047;
constexpr float leftPanelWidth = 330.0F;

struct Body {
    std::string name;
    std::string type;
    double mass;
    double semiMajorAxis;
    double eccentricity;
    double periapsisAngle;
    double initialAnomaly;
    glm::dvec2 position{0.0};
    glm::dvec2 velocity{0.0};
    ImU32 color;
    float visualRadius;
    std::vector<glm::dvec2> trail;
};

struct Star {
    ImVec2 position;
    float radius;
    float brightness;
};

constexpr std::array<const char*, 9> bodyNames = {
    "Soleil", "Mercure", "Venus", "Terre", "Mars",
    "Jupiter", "Saturne", "Uranus", "Neptune"
};

std::vector<Body> makeSolarSystem() {
    const ImU32 sunColor = IM_COL32(255, 195, 76, 255);
    std::vector<Body> bodies;
    bodies.reserve(bodyNames.size());
    bodies.push_back({"Soleil", "Etoile", 1.0, 0.0, 0.0, 0.0, 0.0,
                      glm::dvec2(0.0), glm::dvec2(0.0), sunColor, 14.0F, {}});

    struct PlanetData {
        const char* name;
        double mass;
        double axis;
        double eccentricity;
        double periapsisAngle;
        double anomaly;
        ImU32 color;
        float radius;
    };

    const std::array<PlanetData, 8> planets = {{
        {"Mercure", 1.6601e-7, 0.387098, 0.2056, 0.2, 1.3,
         IM_COL32(184, 164, 151, 255), 4.0F},
        {"Venus", 2.4478e-6, 0.723332, 0.0068, 2.2, 4.7,
         IM_COL32(238, 187, 111, 255), 6.0F},
        {"Terre", 3.0035e-6, 1.000000, 0.0167, 4.1, 0.7,
         IM_COL32(80, 155, 255, 255), 6.5F},
        {"Mars", 3.2272e-7, 1.523679, 0.0934, 0.7, 3.4,
         IM_COL32(244, 106, 77, 255), 5.2F},
        {"Jupiter", 9.5458e-4, 5.20260, 0.0489, 1.1, 5.1,
         IM_COL32(222, 174, 133, 255), 10.0F},
        {"Saturne", 2.8581e-4, 9.55491, 0.0565, 3.8, 2.5,
         IM_COL32(235, 213, 147, 255), 8.5F},
        {"Uranus", 4.3662e-5, 19.2184, 0.0463, 5.3, 4.1,
         IM_COL32(135, 223, 225, 255), 7.0F},
        {"Neptune", 5.1514e-5, 30.1104, 0.0095, 2.9, 0.2,
         IM_COL32(93, 125, 255, 255), 7.0F}
    }};

    for (const PlanetData& planet : planets) {
        const double p = planet.axis * (1.0 - planet.eccentricity * planet.eccentricity);
        const double radius = p / (1.0 + planet.eccentricity * std::cos(planet.anomaly));
        const double mu = gravitationalConstant * (1.0 + planet.mass);
        const double radialSpeed = std::sqrt(mu / p) * planet.eccentricity
            * std::sin(planet.anomaly);
        const double tangentialSpeed = std::sqrt(mu / p)
            * (1.0 + planet.eccentricity * std::cos(planet.anomaly));
        const double longitude = planet.periapsisAngle + planet.anomaly;
        const glm::dvec2 radial(std::cos(longitude), std::sin(longitude));
        const glm::dvec2 tangent(-radial.y, radial.x);

        Body body{planet.name, "Planete", planet.mass, planet.axis, planet.eccentricity,
                  planet.periapsisAngle, planet.anomaly, radial * radius,
                  radial * radialSpeed + tangent * tangentialSpeed,
                  planet.color, planet.radius, {}};
        bodies.push_back(std::move(body));
    }

    glm::dvec2 centerOfMass(0.0);
    glm::dvec2 totalMomentum(0.0);
    double totalMass = 0.0;
    for (const Body& body : bodies) {
        centerOfMass += body.position * body.mass;
        totalMomentum += body.velocity * body.mass;
        totalMass += body.mass;
    }
    centerOfMass /= totalMass;
    totalMomentum /= totalMass;
    for (Body& body : bodies) {
        body.position -= centerOfMass;
        body.velocity -= totalMomentum;
    }
    return bodies;
}

glm::dvec2 accelerationOn(const std::vector<Body>& bodies, std::size_t bodyIndex) {
    glm::dvec2 acceleration(0.0);
    const glm::dvec2 position = bodies[bodyIndex].position;
    for (std::size_t otherIndex = 0; otherIndex < bodies.size(); ++otherIndex) {
        if (bodyIndex == otherIndex) {
            continue;
        }
        const glm::dvec2 displacement = bodies[otherIndex].position - position;
        const double distanceSquared = glm::dot(displacement, displacement) + 1e-12;
        acceleration += gravitationalConstant * bodies[otherIndex].mass
            * displacement / (distanceSquared * std::sqrt(distanceSquared));
    }
    return acceleration;
}

class SolarSystem {
public:
    SolarSystem()
        : bodies_(makeSolarSystem()) {
        resetTrails();
    }

    void reset() {
        bodies_ = makeSolarSystem();
        simulationYears_ = 0.0;
        trailTimer_ = 0.0;
        resetTrails();
    }

    void update(double realDeltaSeconds) {
        if (paused || realDeltaSeconds <= 0.0) {
            return;
        }
        const double yearsToAdvance = realDeltaSeconds * daysPerSecond / 365.256363004;
        const int steps = std::max(1, static_cast<int>(std::ceil(yearsToAdvance / 0.0007)));
        const double step = yearsToAdvance / static_cast<double>(steps);

        for (int i = 0; i < steps; ++i) {
            integrate(step);
        }
        simulationYears_ += yearsToAdvance;

        trailTimer_ += yearsToAdvance;
        while (trailTimer_ >= 0.004) {
            addTrailPoint();
            trailTimer_ -= 0.004;
        }
    }

    void resetTrails() {
        for (Body& body : bodies_) {
            body.trail.clear();
            body.trail.push_back(body.position);
        }
    }

    const std::vector<Body>& bodies() const { return bodies_; }
    double simulationYears() const { return simulationYears_; }

    double orbitalPeriodYears(const Body& body) const {
        return std::sqrt(std::pow(body.semiMajorAxis, 3.0) / (1.0 + body.mass));
    }

    glm::dvec2 acceleration(std::size_t index) const {
        return accelerationOn(bodies_, index);
    }

    bool paused = false;
    bool showTrails = true;
    bool showOrbitGuides = true;
    bool showGravityVector = true;
    float daysPerSecond = 45.0F;
    float zoom = 1.0F;
    int selectedBody = 3;

private:
    void integrate(double dt) {
        std::vector<glm::dvec2> oldAccelerations;
        oldAccelerations.reserve(bodies_.size());
        for (std::size_t i = 0; i < bodies_.size(); ++i) {
            oldAccelerations.push_back(accelerationOn(bodies_, i));
        }
        for (std::size_t i = 0; i < bodies_.size(); ++i) {
            bodies_[i].position += bodies_[i].velocity * dt
                + 0.5 * oldAccelerations[i] * dt * dt;
        }
        for (std::size_t i = 0; i < bodies_.size(); ++i) {
            const glm::dvec2 newAcceleration = accelerationOn(bodies_, i);
            bodies_[i].velocity += 0.5 * (oldAccelerations[i] + newAcceleration) * dt;
        }
    }

    void addTrailPoint() {
        for (Body& body : bodies_) {
            if (body.mass > 0.0 && body.name != "Soleil") {
                body.trail.push_back(body.position);
                if (body.trail.size() > 900) {
                    body.trail.erase(body.trail.begin(), body.trail.begin() + 180);
                }
            }
        }
    }

    std::vector<Body> bodies_;
    double simulationYears_ = 0.0;
    double trailTimer_ = 0.0;
};

class SolarRenderer {
public:
    SolarRenderer() {
        unsigned int seed = 0x5EED1234U;
        auto next = [&seed]() {
            seed = seed * 1664525U + 1013904223U;
            return seed;
        };
        stars_.reserve(180);
        for (int i = 0; i < 180; ++i) {
            const float x = static_cast<float>(next() % 10000U) / 10000.0F;
            const float y = static_cast<float>(next() % 10000U) / 10000.0F;
            const float radius = 0.5F + static_cast<float>(next() % 15U) / 10.0F;
            const float brightness = 0.18F + static_cast<float>(next() % 70U) / 100.0F;
            stars_.push_back({ImVec2(x, y), radius, brightness});
        }
    }

    void draw(const SolarSystem& system, const ImVec2& displaySize, double time) const {
        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        draw->AddRectFilled(ImVec2(0, 0), displaySize, IM_COL32(5, 9, 22, 255));

        for (const Star& star : stars_) {
            const float twinkle = 0.72F + 0.28F
                * static_cast<float>(std::sin(time * 1.7 + star.position.x * 47.0F));
            const int alpha = static_cast<int>(255.0F * star.brightness * twinkle);
            draw->AddCircleFilled(
                ImVec2(star.position.x * displaySize.x, star.position.y * displaySize.y),
                star.radius, IM_COL32(155, 190, 235, alpha), 8);
        }

        const ImVec2 center(leftPanelWidth + (displaySize.x - leftPanelWidth) * 0.51F,
                            displaySize.y * 0.53F);
        const float maxRadius = std::max(150.0F,
            std::min((displaySize.x - leftPanelWidth) * 0.46F, displaySize.y * 0.43F))
            * system.zoom;
        const double maxAU = system.bodies().back().semiMajorAxis;
        auto mapPoint = [&](const glm::dvec2& position) {
            const glm::dvec2 relative = position - system.bodies()[0].position;
            const double distance = glm::length(relative);
            if (distance < 1e-14) {
                return center;
            }
            const double compression = std::log1p(distance) / std::log1p(maxAU);
            const float radius = static_cast<float>(compression) * maxRadius;
            const glm::dvec2 direction = relative / distance;
            return ImVec2(center.x + static_cast<float>(direction.x) * radius,
                          center.y - static_cast<float>(direction.y) * radius);
        };

        const auto& bodies = system.bodies();
        if (system.showOrbitGuides) {
            for (std::size_t i = 1; i < bodies.size(); ++i) {
                const Body& body = bodies[i];
                ImVec2 previous = orbitPoint(body, 0.0, center, maxRadius, maxAU);
                for (int segment = 1; segment <= 180; ++segment) {
                    const double anomaly = 2.0 * pi * segment / 180.0;
                    const ImVec2 point = orbitPoint(body, anomaly, center, maxRadius, maxAU);
                    draw->AddLine(previous, point,
                                  body.color == IM_COL32(80, 155, 255, 255)
                                      ? IM_COL32(80, 155, 255, 60)
                                      : IM_COL32(130, 155, 190, 32),
                                  1.0F);
                    previous = point;
                }
            }
        }

        if (system.showTrails) {
            for (std::size_t i = 1; i < bodies.size(); ++i) {
                const auto& trail = bodies[i].trail;
                if (trail.size() < 2) {
                    continue;
                }
                for (std::size_t point = 1; point < trail.size(); ++point) {
                    const float fade = static_cast<float>(point)
                        / static_cast<float>(trail.size());
                    const int alpha = static_cast<int>(25.0F + fade * 145.0F);
                    draw->AddLine(mapPoint(trail[point - 1]), mapPoint(trail[point]),
                                  withAlpha(bodies[i].color, alpha),
                                  i == static_cast<std::size_t>(system.selectedBody) ? 2.2F : 1.3F);
                }
            }
        }

        if (system.showGravityVector && system.selectedBody > 0) {
            const std::size_t index = static_cast<std::size_t>(system.selectedBody);
            const glm::dvec2 acceleration = system.acceleration(index);
            const double magnitude = glm::length(acceleration);
            if (magnitude > 0.0) {
                const glm::dvec2 direction = acceleration / magnitude;
                const ImVec2 from = mapPoint(bodies[index].position);
                const ImVec2 to = mapPoint(bodies[index].position + direction * 0.35);
                draw->AddLine(from, to, IM_COL32(255, 93, 118, 245), 2.5F);
                draw->AddTriangleFilled(to, ImVec2(to.x - 6, to.y - 3),
                                        ImVec2(to.x - 6, to.y + 3),
                                        IM_COL32(255, 93, 118, 245));
                draw->AddText(ImVec2(to.x + 5, to.y - 10), IM_COL32(255, 144, 156, 255), "g");
            }
        }

        drawSun(draw, center, time);
        for (std::size_t i = 1; i < bodies.size(); ++i) {
            const ImVec2 point = mapPoint(bodies[i].position);
            const float radius = bodies[i].visualRadius;
            if (static_cast<int>(i) == system.selectedBody) {
                draw->AddCircle(point, radius + 5.0F, IM_COL32(255, 255, 255, 180), 32, 1.4F);
            }
            draw->AddCircleFilled(point, radius + 3.0F, withAlpha(bodies[i].color, 36), 32);
            draw->AddCircleFilled(point, radius, bodies[i].color, 32);
            draw->AddCircle(point, radius, withAlpha(bodies[i].color, 220), 32, 1.0F);
            draw->AddText(ImVec2(point.x + radius + 6.0F, point.y - 7.0F),
                          static_cast<int>(i) == system.selectedBody
                              ? IM_COL32(245, 249, 255, 255)
                              : IM_COL32(150, 169, 195, 205),
                          bodies[i].name.c_str());
        }

        draw->AddText(ImVec2(center.x + 18.0F, center.y + 12.0F),
                      IM_COL32(255, 210, 115, 255), "SOLEIL");
        draw->AddText(ImVec2(displaySize.x - 223.0F, displaySize.y - 28.0F),
                      IM_COL32(129, 150, 181, 190), "ECHELLE RADIALE NON LINEAIRE");
    }

private:
    static ImU32 withAlpha(ImU32 color, int alpha) {
        return (color & 0x00FFFFFFU) | (static_cast<ImU32>(alpha) << 24U);
    }

    static ImVec2 orbitPoint(const Body& body, double anomaly, const ImVec2& center,
                             float maxRadius, double maxAU) {
        const double radius = body.semiMajorAxis * (1.0 - body.eccentricity * body.eccentricity)
            / (1.0 + body.eccentricity * std::cos(anomaly));
        const double angle = body.periapsisAngle + anomaly;
        const double compression = std::log1p(radius) / std::log1p(maxAU);
        const float screenRadius = static_cast<float>(compression) * maxRadius;
        return ImVec2(center.x + static_cast<float>(std::cos(angle)) * screenRadius,
                      center.y - static_cast<float>(std::sin(angle)) * screenRadius);
    }

    static void drawSun(ImDrawList* draw, const ImVec2& center, double time) {
        const float pulse = 1.0F + 0.035F * static_cast<float>(std::sin(time * 2.0));
        draw->AddCircleFilled(center, 28.0F * pulse, IM_COL32(255, 142, 43, 26), 48);
        draw->AddCircleFilled(center, 21.0F * pulse, IM_COL32(255, 175, 58, 42), 48);
        draw->AddCircleFilled(center, 14.0F * pulse, IM_COL32(255, 190, 71, 255), 48);
        draw->AddCircleFilled(ImVec2(center.x - 4.0F, center.y - 4.0F), 5.0F,
                              IM_COL32(255, 239, 177, 235), 24);
    }

    std::vector<Star> stars_;
};

void setupStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0F;
    style.FrameRounding = 6.0F;
    style.GrabRounding = 6.0F;
    style.WindowPadding = ImVec2(18.0F, 16.0F);
    style.FramePadding = ImVec2(10.0F, 7.0F);
    style.ItemSpacing = ImVec2(9.0F, 10.0F);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.035F, 0.055F, 0.095F, 0.94F);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.055F, 0.075F, 0.12F, 0.7F);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.11F, 0.15F, 0.22F, 1.0F);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.16F, 0.23F, 0.34F, 1.0F);
    style.Colors[ImGuiCol_Button] = ImVec4(0.13F, 0.34F, 0.52F, 1.0F);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.18F, 0.46F, 0.67F, 1.0F);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.37F, 0.83F, 1.0F, 1.0F);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.25F, 0.7F, 0.94F, 1.0F);
    style.Colors[ImGuiCol_Header] = ImVec4(0.13F, 0.29F, 0.43F, 1.0F);
}

void drawControls(SolarSystem& system) {
    ImGui::SetNextWindowPos(ImVec2(18.0F, 18.0F), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(leftPanelWidth - 36.0F, 0.0F), ImGuiCond_Always);
    ImGui::Begin("Gravitation", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::TextColored(ImVec4(0.38F, 0.83F, 1.0F, 1.0F), "ATELIER ORBITAL");
    ImGui::TextUnformatted("Le systeme solaire");
    ImGui::Separator();
    ImGui::TextDisabled("GRAVITATION UNIVERSELLE");
    ImGui::Text("F = G  m1 m2 / r^2");
    ImGui::TextWrapped("Chaque corps attire tous les autres. Les orbites emergent de cette force.");
    ImGui::Spacing();

    if (system.paused) {
        if (ImGui::Button("Reprendre", ImVec2(138.0F, 38.0F))) {
            system.paused = false;
        }
    } else if (ImGui::Button("Pause", ImVec2(138.0F, 38.0F))) {
        system.paused = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reinitialiser", ImVec2(132.0F, 38.0F))) {
        system.reset();
    }

    ImGui::SliderFloat("Jours / seconde", &system.daysPerSecond, 1.0F, 3650.0F, "%.0f j/s");
    ImGui::SliderFloat("Zoom", &system.zoom, 0.65F, 1.5F, "%.2fx");
    ImGui::Checkbox("Trajectoires simulees", &system.showTrails);
    ImGui::Checkbox("Orbits de reference", &system.showOrbitGuides);
    ImGui::Checkbox("Vecteur gravite g", &system.showGravityVector);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("CORPS CELESTE");
    ImGui::SetNextItemWidth(-1.0F);
    if (ImGui::BeginCombo("##corps", bodyNames[static_cast<std::size_t>(system.selectedBody)])) {
        for (int i = 0; i < static_cast<int>(bodyNames.size()); ++i) {
            const bool selected = system.selectedBody == i;
            if (ImGui::Selectable(bodyNames[static_cast<std::size_t>(i)], selected)) {
                system.selectedBody = i;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    const Body& selected = system.bodies()[static_cast<std::size_t>(system.selectedBody)];
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.57F, 0.82F, 1.0F, 1.0F), "%s", selected.name.c_str());
    if (system.selectedBody == 0) {
        ImGui::Text("Masse : 1 masse solaire");
        ImGui::Text("Centre de masse du systeme");
    } else {
        const double distance = glm::length(selected.position - system.bodies()[0].position);
        const double speed = glm::length(selected.velocity) * kilometersPerAuPerYear;
        const double period = system.orbitalPeriodYears(selected);
        const double massEarths = selected.mass * 332946.0;
        const glm::dvec2 gravity = system.acceleration(
            static_cast<std::size_t>(system.selectedBody));
        ImGui::Text("Distance au Soleil : %.3f AU", distance);
        ImGui::Text("Vitesse orbitale : %.2f km/s", speed);
        ImGui::Text("Masse : %.3g masses terrestres", massEarths);
        ImGui::Text("Excentricite : %.4f", selected.eccentricity);
        ImGui::Text("Periode de Kepler : %.2f ans", period);
        ImGui::Text("Acceleration : %.3g AU/an^2", glm::length(gravity));
    }
    ImGui::Text("Temps simule : %.2f ans", system.simulationYears());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("UN MODELE A L'ECHELLE");
    ImGui::TextWrapped("Distances, masses et vitesses orbitales approximees. Les tailles des planetes et l'echelle radiale sont accentuees pour rester visibles.");
    ImGui::TextDisabled("OpenGL 4.1  |  GLAD + GLM");

    ImGui::End();
}

} // namespace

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
        initialWidth, initialHeight, "Gravitation newtonienne | Systeme solaire", nullptr, nullptr);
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
    setupStyle();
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

    SolarSystem system;
    SolarRenderer renderer;
    double previousTime = glfwGetTime();

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwPollEvents();
        const double currentTime = glfwGetTime();
        const double deltaTime = std::clamp(currentTime - previousTime, 0.0, 0.05);
        previousTime = currentTime;
        system.update(deltaTime);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
        renderer.draw(system, displaySize, currentTime);
        drawControls(system);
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
