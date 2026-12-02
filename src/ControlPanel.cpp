#include "viazel/ControlPanel.hpp"

#include "imgui.h"

#include <algorithm>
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

void drawPlot(const char* label, const std::vector<float>& values, const char* overlay) {
    if (values.empty()) {
        ImGui::TextDisabled("%s : en attente...", label);
        return;
    }
    const auto [minIt, maxIt] = std::minmax_element(values.begin(), values.end());
    float minVal = *minIt;
    float maxVal = *maxIt;
    if (maxVal - minVal < 1e-4F) {
        minVal -= 0.05F;
        maxVal += 0.05F;
    } else {
        const float margin = (maxVal - minVal) * 0.12F;
        minVal -= margin;
        maxVal += margin;
    }
    ImGui::PlotLines(label, values.data(), static_cast<int>(values.size()),
                     0, overlay, minVal, maxVal, ImVec2(-1.0F, 56.0F));
}

} // namespace

void setupStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0F;
    style.FrameRounding = 6.0F;
    style.GrabRounding = 6.0F;
    style.TabRounding = 6.0F;
    style.WindowPadding = ImVec2(18.0F, 16.0F);
    style.FramePadding = ImVec2(10.0F, 7.0F);
    style.ItemSpacing = ImVec2(9.0F, 9.0F);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.035F, 0.055F, 0.095F, 0.94F);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.055F, 0.075F, 0.12F, 0.7F);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.11F, 0.15F, 0.22F, 1.0F);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.16F, 0.23F, 0.34F, 1.0F);
    style.Colors[ImGuiCol_Button] = ImVec4(0.13F, 0.34F, 0.52F, 1.0F);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.18F, 0.46F, 0.67F, 1.0F);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.37F, 0.83F, 1.0F, 1.0F);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.25F, 0.7F, 0.94F, 1.0F);
    style.Colors[ImGuiCol_Header] = ImVec4(0.13F, 0.29F, 0.43F, 1.0F);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.09F, 0.15F, 0.24F, 1.0F);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.18F, 0.42F, 0.62F, 1.0F);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(0.14F, 0.34F, 0.52F, 1.0F);
    style.Colors[ImGuiCol_PlotLines] = ImVec4(0.37F, 0.83F, 1.0F, 1.0F);
}

void handleKeyboardShortcuts(SolarSystem& system) {
    if (ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
        system.paused = !system.paused;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_R, false)) {
        system.reset();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_C, false)) {
        system.camera.recenter();
        system.camera.zoom = 1.0F;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F, false)) {
        system.camera.followSelected = !system.camera.followSelected;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_T, false)) {
        system.showTrails = !system.showTrails;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_G, false)) {
        system.showGravityVector = !system.showGravityVector;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_V, false)) {
        system.showVelocityVector = !system.showVelocityVector;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_H, false)) {
        system.hideControlPanel = !system.hideControlPanel;
    }

    constexpr std::array<ImGuiKey, 9> kNumberKeys = {
        ImGuiKey_1, ImGuiKey_2, ImGuiKey_3, ImGuiKey_4, ImGuiKey_5,
        ImGuiKey_6, ImGuiKey_7, ImGuiKey_8, ImGuiKey_9
    };
    for (std::size_t i = 0; i < kNumberKeys.size(); ++i) {
        if (ImGui::IsKeyPressed(kNumberKeys[i], false) && i < system.bodies().size()) {
            system.selectedBody = static_cast<int>(i);
        }
    }
}

void drawControls(SolarSystem& system) {
    if (system.hideControlPanel) {
        ImGui::SetNextWindowPos(ImVec2(18.0F, 18.0F), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(0.0F, 0.0F), ImGuiCond_Always);
        ImGui::Begin("HudMinimal", nullptr,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::TextColored(ImVec4(0.38F, 0.83F, 1.0F, 1.0F), "ATELIER ORBITAL");
        ImGui::SameLine();
        ImGui::Text("| %.2f ans", system.simulationYears());
        ImGui::SameLine();
        if (ImGui::Button(system.paused ? "Reprendre" : "Pause")) {
            system.paused = !system.paused;
        }
        ImGui::SameLine();
        if (ImGui::Button("Panneau [H]")) {
            system.hideControlPanel = false;
        }
        ImGui::End();
        return;
    }

    ImGui::SetNextWindowPos(ImVec2(18.0F, 18.0F), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(kLeftPanelWidth - 36.0F, 0.0F), ImGuiCond_Always);
    ImGui::Begin("Gravitation", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::TextColored(ImVec4(0.38F, 0.83F, 1.0F, 1.0F), "ATELIER ORBITAL");
    ImGui::SameLine(kLeftPanelWidth - 114.0F);
    if (ImGui::SmallButton("HUD [H]")) {
        system.hideControlPanel = true;
    }
    ImGui::TextUnformatted(presetLabel(system.preset()));
    ImGui::Separator();

    if (ImGui::BeginTabBar("AtelierTabs")) {
        if (ImGui::BeginTabItem("Controles")) {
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
                if (ImGui::Button("Reprendre", ImVec2(138.0F, 34.0F))) {
                    system.paused = false;
                }
            } else if (ImGui::Button("Pause", ImVec2(138.0F, 34.0F))) {
                system.paused = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Reinitialiser", ImVec2(132.0F, 34.0F))) {
                system.reset();
            }

            if (system.paused) {
                if (ImGui::Button("+1 jour (pas-a-pas)", ImVec2(-1.0F, 0.0F))) {
                    system.stepDays(1.0);
                }
            }

            ImGui::SliderFloat("Jours / s", &system.daysPerSecond, 1.0F, 3650.0F, "%.0f j/s");
            if (ImGui::Button("1 j/s", ImVec2(62.0F, 0.0F))) system.daysPerSecond = 1.0F;
            ImGui::SameLine();
            if (ImGui::Button("30 j/s", ImVec2(64.0F, 0.0F))) system.daysPerSecond = 30.0F;
            ImGui::SameLine();
            if (ImGui::Button("1 an/s", ImVec2(64.0F, 0.0F))) system.daysPerSecond = 365.0F;
            ImGui::SameLine();
            if (ImGui::Button("1000", ImVec2(58.0F, 0.0F))) system.daysPerSecond = 1000.0F;

            ImGui::Checkbox("Inverser le temps (Verlet)", &system.reverseTime);

            ImGui::SliderFloat("Zoom", &system.camera.zoom, kMinZoom, kMaxZoom, "%.2fx",
                               ImGuiSliderFlags_Logarithmic);

            float gravityFloat = static_cast<float>(system.gravityMultiplier);
            if (ImGui::SliderFloat("Gravite G", &gravityFloat, 0.1F, 3.0F, "%.2fx")) {
                system.gravityMultiplier = static_cast<double>(gravityFloat);
                system.resetEnergyBaseline();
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
            ImGui::Checkbox("Grille polaire (AU)", &system.showPolarGrid);
            ImGui::Checkbox("Vecteur gravite g", &system.showGravityVector);
            ImGui::Checkbox("Vecteur vitesse v", &system.showVelocityVector);
            ImGui::Checkbox("Collisions / Fusion", &system.enableCollisions);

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
                    ImGui::Text("Distance primaire : %.3f AU", distance);
                    ImGui::Text("Vitesse orbitale : %.2f km/s", speed);
                    ImGui::Text("Masse : %.3g Terres", massEarths);
                    if (selected.semiMajorAxis > 0.0) {
                        ImGui::Text("Periode Kepler : %.2f ans", period);
                    }
                }
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Bac a sable")) {
            ImGui::TextWrapped("Configurez un astre et activez le lancer par clic-glisser sur la scene.");
            ImGui::Spacing();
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
            if (ImGui::Button(active ? "Desactiver Slingshot" : "Lancer par clic-glisser",
                              ImVec2(-1.0F, 36.0F))) {
                system.sandbox.slingshotActive = !system.sandbox.slingshotActive;
            }
            if (active) {
                ImGui::PopStyleColor();
            }

            ImGui::Separator();
            const auto& bodies = system.bodies();
            if (bodies.size() > 1 && system.selectedBody > 0 &&
                static_cast<std::size_t>(system.selectedBody) < bodies.size()) {
                if (ImGui::Button("Supprimer l'astre selectionne", ImVec2(-1.0F, 0.0F))) {
                    system.removeBody(static_cast<std::size_t>(system.selectedBody));
                }
            } else {
                ImGui::TextDisabled("Selectionnez une planete pour pouvoir la supprimer.");
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Telemetrie")) {
            const double k = system.kineticEnergy();
            const double u = system.potentialEnergy();
            const double e = k + u;
            const double driftPpm = system.relativeEnergyDriftPpm();
            const double l = system.angularMomentum();

            ImGui::TextDisabled("CONSERVATION DU SYSTEME");
            ImGui::Text("Energie cinetique K : %.4g", k);
            ImGui::Text("Energie potentielle U : %.4g", u);
            ImGui::Text("Energie totale E : %.4g", e);
            ImGui::Text("Derive dE/E0 : %+.3f ppm", driftPpm);
            ImGui::Text("Moment cinetique L : %.4g", l);

            ImGui::Separator();
            const auto& bodies = system.bodies();
            if (system.selectedBody > 0 &&
                static_cast<std::size_t>(system.selectedBody) < bodies.size()) {
                const std::size_t idx = static_cast<std::size_t>(system.selectedBody);
                const double specEnergy = system.specificOrbitalEnergy(idx);
                const double oscA = system.osculatingSemiMajorAxisAu(idx);
                const double oscE = system.osculatingEccentricity(idx);

                ImGui::TextDisabled("ELEMENTS OSCULATEURS (%s)", bodies[idx].name.c_str());
                ImGui::Text("Energie specifique : %.3f AU^2/an^2", specEnergy);
                if (oscA > 0.0) {
                    ImGui::Text("Demi-grand axe a : %.4f AU", oscA);
                } else {
                    ImGui::TextColored(ImVec4(1.0F, 0.65F, 0.35F, 1.0F), "Trajectoire hyperbolique");
                }
                ImGui::Text("Excentricite e : %.4f", oscE);

                ImGui::Spacing();
                const auto& telemetry = system.telemetry();
                drawPlot("##dist", telemetry.distanceAu, "Distance au primaire (AU)");
                drawPlot("##speed", telemetry.speedKmS, "Vitesse orbitale (km/s)");
            } else {
                ImGui::TextDisabled("Selectionnez un astre en orbite pour les courbes.");
            }

            ImGui::Separator();
            ImGui::TextDisabled("RACCOURCIS CLAVIER");
            ImGui::TextWrapped("Espace: Pause | R: Reset | C: Recentrer | F: Suivre | T: Traces | G: g | V: v | H: HUD | 1-9: Astre");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::Text("Temps : %.2f ans  |  Corps : %zu",
                system.simulationYears(), system.bodies().size());

    ImGui::End();
}

} // namespace viazel
