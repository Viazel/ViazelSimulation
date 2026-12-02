#include "viazel/SolarRenderer.hpp"

#include <algorithm>
#include <cmath>

namespace viazel {

SolarRenderer::SolarRenderer() {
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
        stars_.push_back({x, y, radius, brightness});
    }
}

void SolarRenderer::draw(const SolarSystem& system, const ImVec2& displaySize, double time) const {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    draw->AddRectFilled(ImVec2(0, 0), displaySize, IM_COL32(5, 9, 22, 255));

    for (const Star& star : stars_) {
        const float twinkle = 0.72F + 0.28F
            * static_cast<float>(std::sin(time * 1.7 + star.x * 47.0F));
        const int alpha = static_cast<int>(255.0F * star.brightness * twinkle);
        draw->AddCircleFilled(
            ImVec2(star.x * displaySize.x, star.y * displaySize.y),
            star.radius, IM_COL32(155, 190, 235, alpha), 8);
    }

    const auto& bodies = system.bodies();
    if (bodies.empty()) {
        return;
    }

    const ImVec2 center(kLeftPanelWidth + (displaySize.x - kLeftPanelWidth) * 0.51F,
                        displaySize.y * 0.53F);
    const float maxRadius = std::max(150.0F,
        std::min((displaySize.x - kLeftPanelWidth) * 0.46F, displaySize.y * 0.43F))
        * system.zoom;

    double maxAU = 1.0;
    for (const Body& body : bodies) {
        maxAU = std::max(maxAU, body.semiMajorAxis);
    }

    auto mapPoint = [&](const glm::dvec2& position) {
        const glm::dvec2 relative = position - bodies[0].position;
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

    if (system.showOrbitGuides) {
        for (std::size_t i = 1; i < bodies.size(); ++i) {
            const Body& body = bodies[i];
            if (body.semiMajorAxis <= 0.0) {
                continue;
            }
            ImVec2 previous = orbitPoint(body, 0.0, center, maxRadius, maxAU);
            const bool isEarth = body.name == "Terre";
            const ImU32 guideColor = isEarth
                ? IM_COL32(80, 155, 255, 60)
                : IM_COL32(130, 155, 190, 32);
            for (int segment = 1; segment <= 180; ++segment) {
                const double anomaly = 2.0 * kPi * segment / 180.0;
                const ImVec2 point = orbitPoint(body, anomaly, center, maxRadius, maxAU);
                draw->AddLine(previous, point, guideColor, 1.0F);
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

    if (system.showGravityVector && system.selectedBody > 0 &&
        static_cast<std::size_t>(system.selectedBody) < bodies.size()) {
        const std::size_t index = static_cast<std::size_t>(system.selectedBody);
        const glm::dvec2 acceleration = system.acceleration(index);
        const double magnitude = glm::length(acceleration);
        if (magnitude > 0.0) {
            const glm::dvec2 direction = acceleration / magnitude;
            const ImVec2 from = mapPoint(bodies[index].position);
            constexpr float arrowLengthPx = 46.0F;
            const ImVec2 to(from.x + static_cast<float>(direction.x) * arrowLengthPx,
                            from.y - static_cast<float>(direction.y) * arrowLengthPx);
            drawArrow(draw, from, to, IM_COL32(255, 93, 118, 245), 2.5F);
            draw->AddText(ImVec2(to.x + 6.0F, to.y - 10.0F),
                          IM_COL32(255, 144, 156, 255), "g");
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
        draw->AddCircleFilled(point, radius, toImU32(bodies[i].color), 32);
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

ImU32 SolarRenderer::toImU32(Color color) {
    return IM_COL32(color.r, color.g, color.b, color.a);
}

ImU32 SolarRenderer::withAlpha(Color color, int alpha) {
    return IM_COL32(color.r, color.g, color.b, std::clamp(alpha, 0, 255));
}

ImVec2 SolarRenderer::orbitPoint(const Body& body, double anomaly, const ImVec2& center,
                                 float maxRadius, double maxAU) {
    const double radius = body.semiMajorAxis * (1.0 - body.eccentricity * body.eccentricity)
        / (1.0 + body.eccentricity * std::cos(anomaly));
    const double angle = body.periapsisAngle + anomaly;
    const double compression = std::log1p(radius) / std::log1p(maxAU);
    const float screenRadius = static_cast<float>(compression) * maxRadius;
    return ImVec2(center.x + static_cast<float>(std::cos(angle)) * screenRadius,
                  center.y - static_cast<float>(std::sin(angle)) * screenRadius);
}

void SolarRenderer::drawSun(ImDrawList* draw, const ImVec2& center, double time) {
    const float pulse = 1.0F + 0.035F * static_cast<float>(std::sin(time * 2.0));
    draw->AddCircleFilled(center, 28.0F * pulse, IM_COL32(255, 142, 43, 26), 48);
    draw->AddCircleFilled(center, 21.0F * pulse, IM_COL32(255, 175, 58, 42), 48);
    draw->AddCircleFilled(center, 14.0F * pulse, IM_COL32(255, 190, 71, 255), 48);
    draw->AddCircleFilled(ImVec2(center.x - 4.0F, center.y - 4.0F), 5.0F,
                          IM_COL32(255, 239, 177, 235), 24);
}

void SolarRenderer::drawArrow(ImDrawList* draw, const ImVec2& from, const ImVec2& to,
                              ImU32 color, float thickness) {
    draw->AddLine(from, to, color, thickness);
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-3F) {
        return;
    }
    const float ux = dx / len;
    const float uy = dy / len;
    const float px = -uy;
    const float py = ux;
    constexpr float headLength = 8.0F;
    constexpr float headHalfWidth = 4.0F;
    const ImVec2 base(to.x - ux * headLength, to.y - uy * headLength);
    const ImVec2 left(base.x + px * headHalfWidth, base.y + py * headHalfWidth);
    const ImVec2 right(base.x - px * headHalfWidth, base.y - py * headHalfWidth);
    draw->AddTriangleFilled(to, left, right, color);
}

} // namespace viazel
