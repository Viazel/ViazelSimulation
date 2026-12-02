#pragma once

#include "viazel/SolarSystem.hpp"
#include "imgui.h"

#include <vector>

namespace viazel {

struct ViewportProjection {
    ImVec2 center{0.0F, 0.0F};
    float maxRadius = 150.0F;
    double maxAU = 30.1104;
    ScaleMode scaleMode = ScaleMode::Logarithmic;
    glm::dvec2 primaryPosition{0.0, 0.0};
    glm::dvec2 focusNormalized{0.0, 0.0};
    glm::dvec2 panOffset{0.0, 0.0};

    glm::dvec2 normalizeWorld(const glm::dvec2& position) const;
    ImVec2 mapPoint(const glm::dvec2& position) const;
    glm::dvec2 unmapPoint(const ImVec2& screenPos) const;
};

class SolarRenderer {
public:
    SolarRenderer();

    ViewportProjection computeProjection(const SolarSystem& system, const ImVec2& displaySize) const;
    void handleCanvasInput(SolarSystem& system, const ImVec2& displaySize);
    void draw(const SolarSystem& system, const ImVec2& displaySize, double time) const;

private:
    static ImU32 toImU32(Color color);
    static ImU32 withAlpha(Color color, int alpha);
    static void drawStarBody(ImDrawList* draw, const ImVec2& center, float radius,
                             Color color, double time);
    static void drawPlanetaryRings(ImDrawList* draw, const ImVec2& center, float radius,
                                   Color color, float tiltRadians);
    static void drawArrow(ImDrawList* draw, const ImVec2& from, const ImVec2& to,
                          ImU32 color, float thickness);

    std::vector<Star> stars_;
    bool isDragging_ = false;
    bool dragMoved_ = false;
    ImVec2 dragStartPos_{0.0F, 0.0F};

    bool isSlingshotDragging_ = false;
    ImVec2 slingshotStartScreen_{0.0F, 0.0F};
    ImVec2 slingshotCurrentScreen_{0.0F, 0.0F};
    glm::dvec2 slingshotWorldPos_{0.0, 0.0};

    int hoveredBody_ = -1;
};

} // namespace viazel
