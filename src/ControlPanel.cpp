#include "viazel/ControlPanel.hpp"

#include "imgui.h"

namespace viazel {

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
    ImGui::SetNextWindowSize(ImVec2(kLeftPanelWidth - 36.0F, 0.0F), ImGuiCond_Always);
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
    ImGui::SliderFloat("Zoom", &system.camera.zoom, kMinZoom, kMaxZoom, "%.2fx",
                       ImGuiSliderFlags_Logarithmic);

    int scaleIndex = (system.camera.scaleMode == ScaleMode::Logarithmic) ? 0 : 1;
    ImGui::TextDisabled("ECHELLE & CAMERA");
    if (ImGui::RadioButton("Logarithmique", &scaleIndex, 0)) {
        system.camera.scaleMode = ScaleMode::Logarithmic;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Lineaire", &scaleIndex, 1)) {
        system.camera.scaleMode = ScaleMode::Linear;
    }

    ImGui::Checkbox("Suivre l'astre selectionne", &system.camera.followSelected);
    if (ImGui::Button("Recentrer la vue", ImVec2(-1.0F, 0.0F))) {
        system.camera.recenter();
        system.camera.zoom = 1.0F;
    }

    ImGui::Checkbox("Trajectoires simulees", &system.showTrails);
    ImGui::Checkbox("Orbits de reference", &system.showOrbitGuides);
    ImGui::Checkbox("Vecteur gravite g", &system.showGravityVector);
    ImGui::Checkbox("Vecteur vitesse v", &system.showVelocityVector);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("CORPS CELESTE");
    const auto& bodies = system.bodies();
    if (!bodies.empty()) {
        if (system.selectedBody < 0 || system.selectedBody >= static_cast<int>(bodies.size())) {
            system.selectedBody = 0;
        }
        const std::size_t selectedIndex = static_cast<std::size_t>(system.selectedBody);
        ImGui::SetNextItemWidth(-1.0F);
        if (ImGui::BeginCombo("##corps", bodies[selectedIndex].name.c_str())) {
            for (int i = 0; i < static_cast<int>(bodies.size()); ++i) {
                const bool isSelected = system.selectedBody == i;
                if (ImGui::Selectable(bodies[static_cast<std::size_t>(i)].name.c_str(), isSelected)) {
                    system.selectedBody = i;
                }
                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        const Body& selected = bodies[static_cast<std::size_t>(system.selectedBody)];
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.57F, 0.82F, 1.0F, 1.0F), "%s", selected.name.c_str());
        if (system.selectedBody == 0) {
            ImGui::Text("Masse : %.3g masses solaires", selected.mass);
            ImGui::Text("Centre de masse du systeme");
        } else {
            const std::size_t idx = static_cast<std::size_t>(system.selectedBody);
            const double distance = system.distanceToPrimaryAu(idx);
            const double speed = system.relativeSpeedKmPerS(idx);
            const double period = system.orbitalPeriodYears(selected);
            const double massEarths = selected.mass * kEarthMassesPerSolarMass;
            const glm::dvec2 gravity = system.acceleration(idx);
            ImGui::Text("Distance au Soleil : %.3f AU", distance);
            ImGui::Text("Vitesse orbitale : %.2f km/s", speed);
            ImGui::Text("Masse : %.3g masses terrestres", massEarths);
            ImGui::Text("Excentricite : %.4f", selected.eccentricity);
            ImGui::Text("Periode de Kepler : %.2f ans", period);
            ImGui::Text("Acceleration : %.3g AU/an^2", glm::length(gravity));
        }
    }
    ImGui::Text("Temps simule : %.2f ans", system.simulationYears());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("UN MODELE A L'ECHELLE");
    ImGui::TextWrapped("Molette pour zoomer, glisser pour deplacer la camera, clic sur un astre pour le selectionner.");
    ImGui::TextDisabled("OpenGL 4.1  |  GLAD + GLM");

    ImGui::End();
}

} // namespace viazel
