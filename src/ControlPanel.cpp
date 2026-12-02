#include "viazel/ControlPanel.hpp"

#include "imgui.h"

#include <array>

namespace viazel {

namespace {

const char* presetLabel(SimulationPreset preset) {
    switch (preset) {
    case SimulationPreset::SolarSystemFull:
        return "Systeme solaire complet";
    case SimulationPreset::InnerSolarSystem:
        return "Systeme solaire interne";
    case SimulationPreset::BinaryStar:
        return "Etoile binaire";
    case SimulationPreset::CometEncounter:
        return "Passage de comete";
    }
    return "Systeme solaire complet";
}

constexpr std::array<Color, 5> kSandboxColors = {{
    Color{120, 235, 255, 255},
    Color{255, 132, 108, 255},
    Color{154, 240, 148, 255},
    Color{245, 206, 105, 255},
    Color{202, 152, 255, 255}
}};

} // namespace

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
    ImGui::TextUnformatted(presetLabel(system.preset()));
    ImGui::Separator();

    ImGui::TextDisabled("SCENARIO");
    ImGui::SetNextItemWidth(-1.0F);
    if (ImGui::BeginCombo("##preset", presetLabel(system.preset()))) {
        const std::array<SimulationPreset, 4> presets = {
            SimulationPreset::SolarSystemFull,
            SimulationPreset::InnerSolarSystem,
            SimulationPreset::BinaryStar,
            SimulationPreset::CometEncounter
        };
        for (SimulationPreset candidate : presets) {
            const bool selected = system.preset() == candidate;
            if (ImGui::Selectable(presetLabel(candidate), selected)) {
                system.setPreset(candidate);
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    if (system.paused) {
        if (ImGui::Button("Reprendre", ImVec2(138.0F, 36.0F))) {
            system.paused = false;
        }
    } else if (ImGui::Button("Pause", ImVec2(138.0F, 36.0F))) {
        system.paused = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reinitialiser", ImVec2(132.0F, 36.0F))) {
        system.reset();
    }

    ImGui::SliderFloat("Jours / s", &system.daysPerSecond, 1.0F, 3650.0F, "%.0f j/s");
    ImGui::SliderFloat("Zoom", &system.camera.zoom, kMinZoom, kMaxZoom, "%.2fx",
                       ImGuiSliderFlags_Logarithmic);

    float gravityFloat = static_cast<float>(system.gravityMultiplier);
    if (ImGui::SliderFloat("Gravite G", &gravityFloat, 0.1F, 3.0F, "%.2fx")) {
        system.gravityMultiplier = static_cast<double>(gravityFloat);
    }

    int scaleIndex = (system.camera.scaleMode == ScaleMode::Logarithmic) ? 0 : 1;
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
    ImGui::Checkbox("Collisions / Fusion", &system.enableCollisions);

    if (ImGui::CollapsingHeader("Bac a sable (Ajouter un astre)")) {
        ImGui::InputText("Nom", system.sandbox.name.data(), system.sandbox.name.size());
        ImGui::SliderFloat("Masse (Terres)", &system.sandbox.massEarthMasses,
                           0.001F, 333000.0F, "%.3g", ImGuiSliderFlags_Logarithmic);
        ImGui::SliderFloat("Rayon visuel", &system.sandbox.visualRadius, 3.0F, 15.0F, "%.1f px");

        ImGui::TextDisabled("Couleur");
        for (std::size_t i = 0; i < kSandboxColors.size(); ++i) {
            if (i > 0) {
                ImGui::SameLine();
            }
            const Color& c = kSandboxColors[i];
            const ImVec4 colVec(c.r / 255.0F, c.g / 255.0F, c.b / 255.0F, 1.0F);
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::ColorButton("##palette", colVec, ImGuiColorEditFlags_NoTooltip, ImVec2(24, 24))) {
                system.sandbox.color = c;
            }
            ImGui::PopID();
        }

        ImGui::Checkbox("Orbite circulaire auto", &system.sandbox.autoCircularOrbit);

        const bool active = system.sandbox.slingshotActive;
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18F, 0.58F, 0.45F, 1.0F));
        }
        if (ImGui::Button(active ? "Desactiver le mode Slingshot" : "Lancer par clic-glisser",
                          ImVec2(-1.0F, 0.0F))) {
            system.sandbox.slingshotActive = !system.sandbox.slingshotActive;
        }
        if (active) {
            ImGui::PopStyleColor();
        }
    }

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

        const Body& selected = bodies[selectedIndex];
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.57F, 0.82F, 1.0F, 1.0F), "%s (%s)",
                           selected.name.c_str(), selected.type.c_str());
        if (selectedIndex == 0) {
            ImGui::Text("Masse : %.3g masses solaires", selected.mass);
            ImGui::Text("Astre principal du repere");
        } else {
            const double distance = system.distanceToPrimaryAu(selectedIndex);
            const double speed = system.relativeSpeedKmPerS(selectedIndex);
            const double period = system.orbitalPeriodYears(selected);
            const double massEarths = selected.mass * kEarthMassesPerSolarMass;
            const glm::dvec2 gravity = system.acceleration(selectedIndex);
            ImGui::Text("Distance primaire : %.3f AU", distance);
            ImGui::Text("Vitesse orbitale : %.2f km/s", speed);
            ImGui::Text("Masse : %.3g masses terrestres", massEarths);
            if (selected.semiMajorAxis > 0.0) {
                ImGui::Text("Periode de Kepler : %.2f ans", period);
            }
            ImGui::Text("Acceleration : %.3g AU/an^2", glm::length(gravity));
        }

        if (bodies.size() > 1 && selectedIndex > 0) {
            if (ImGui::Button("Supprimer cet astre", ImVec2(-1.0F, 0.0F))) {
                system.removeBody(selectedIndex);
            }
        }
    }
    ImGui::Text("Temps simule : %.2f ans  |  Corps : %zu",
                system.simulationYears(), system.bodies().size());

    ImGui::End();
}

} // namespace viazel
