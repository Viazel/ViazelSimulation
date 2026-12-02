#pragma once

#include "viazel/SolarSystem.hpp"
#include "imgui.h"

#include <vector>

namespace viazel {

class SolarRenderer {
public:
    SolarRenderer();

    void draw(const SolarSystem& system, const ImVec2& displaySize, double time) const;

private:
    static ImU32 toImU32(Color color);
    static ImU32 withAlpha(Color color, int alpha);
    static ImVec2 orbitPoint(const Body& body, double anomaly, const ImVec2& center,
                             float maxRadius, double maxAU);
    static void drawSun(ImDrawList* draw, const ImVec2& center, double time);
    static void drawArrow(ImDrawList* draw, const ImVec2& from, const ImVec2& to,
                          ImU32 color, float thickness);

    std::vector<Star> stars_;
};

} // namespace viazel
