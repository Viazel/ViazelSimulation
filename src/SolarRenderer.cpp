#include "viazel/SolarRenderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace viazel {

namespace {

constexpr double kSlingshotAuPerYearPerPixel = 0.065;

} // namespace

glm::dvec2 ViewportProjection::normalizeWorld(const glm::dvec2& position) const {
    const glm::dvec2 relative = position - primaryPosition;
    const double distance = glm::length(relative);
    if (distance < 1e-14) {
        return glm::dvec2(0.0);
    }
    const double normalizedRadius = (scaleMode == ScaleMode::Logarithmic)
        ? (std::log1p(distance) / std::log1p(maxAU))
        : (distance / maxAU);
    const glm::dvec2 direction = relative / distance;
    return glm::dvec2(direction.x * normalizedRadius, -direction.y * normalizedRadius);
}

ImVec2 ViewportProjection::mapPoint(const glm::dvec2& position) const {
    const glm::dvec2 viewPos = normalizeWorld(position) - focusNormalized + panOffset;
    return ImVec2(center.x + static_cast<float>(viewPos.x) * maxRadius,
                  center.y + static_cast<float>(viewPos.y) * maxRadius);
}

glm::dvec2 ViewportProjection::unmapPoint(const ImVec2& screenPos) const {
    const glm::dvec2 viewPos(
        static_cast<double>(screenPos.x - center.x) / static_cast<double>(maxRadius),
        static_cast<double>(screenPos.y - center.y) / static_cast<double>(maxRadius));
    const glm::dvec2 norm = viewPos + focusNormalized - panOffset;
    const double rNorm = glm::length(norm);
    if (rNorm < 1e-14) {
        return primaryPosition;
    }
    const double distance = (scaleMode == ScaleMode::Logarithmic)
        ? std::expm1(rNorm * std::log1p(maxAU))
        : (rNorm * maxAU);
    const glm::dvec2 worldDir(norm.x / rNorm, -norm.y / rNorm);
    return primaryPosition + worldDir * distance;
}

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

ViewportProjection SolarRenderer::computeProjection(const SolarSystem& system,
                                                    const ImVec2& displaySize) const {
    ViewportProjection proj;
    proj.center = ImVec2(kLeftPanelWidth + (displaySize.x - kLeftPanelWidth) * 0.51F,
                         displaySize.y * 0.53F);
    proj.maxRadius = std::max(150.0F,
        std::min((displaySize.x - kLeftPanelWidth) * 0.46F, displaySize.y * 0.43F))
        * system.camera.zoom;
    proj.scaleMode = system.camera.scaleMode;
    proj.panOffset = system.camera.panOffset;

    const auto& bodies = system.bodies();
    if (!bodies.empty()) {
        proj.primaryPosition = bodies[0].position;
        double maxAU = 5.0;
        for (const Body& body : bodies) {
            maxAU = std::max(maxAU, body.semiMajorAxis);
            maxAU = std::max(maxAU, glm::length(body.position - bodies[0].position));
        }
        proj.maxAU = maxAU;
        if (system.camera.followSelected && system.selectedBody >= 0 &&
            static_cast<std::size_t>(system.selectedBody) < bodies.size()) {
            proj.focusNormalized = proj.normalizeWorld(
                bodies[static_cast<std::size_t>(system.selectedBody)].position);
        }
    }
    return proj;
}

void SolarRenderer::handleCanvasInput(SolarSystem& system, const ImVec2& displaySize) {
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        isDragging_ = false;
        dragMoved_ = false;
        isSlingshotDragging_ = false;
        return;
    }

    const ViewportProjection proj = computeProjection(system, displaySize);

    if (io.MouseWheel != 0.0F) {
        const float factor = std::pow(1.15F, io.MouseWheel);
        system.camera.zoom = std::clamp(system.camera.zoom * factor, kMinZoom, kMaxZoom);
    }

    const bool panButtonDown = ImGui::IsMouseDown(ImGuiMouseButton_Right) ||
                               ImGui::IsMouseDown(ImGuiMouseButton_Middle);
    if (panButtonDown && (io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F)) {
        system.camera.followSelected = false;
        system.camera.panOffset.x += static_cast<double>(io.MouseDelta.x) / static_cast<double>(proj.maxRadius);
        system.camera.panOffset.y += static_cast<double>(io.MouseDelta.y) / static_cast<double>(proj.maxRadius);
    }

    if (system.sandbox.slingshotActive) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            isSlingshotDragging_ = true;
            slingshotStartScreen_ = io.MousePos;
            slingshotCurrentScreen_ = io.MousePos;
            slingshotWorldPos_ = proj.unmapPoint(io.MousePos);
        }
        if (isSlingshotDragging_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            slingshotCurrentScreen_ = io.MousePos;
        }
        if (isSlingshotDragging_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            const float dx = slingshotCurrentScreen_.x - slingshotStartScreen_.x;
            const float dy = slingshotCurrentScreen_.y - slingshotStartScreen_.y;
            const float dragPixels = std::sqrt(dx * dx + dy * dy);

            glm::dvec2 launchVelocity(0.0);
            if (system.sandbox.autoCircularOrbit || dragPixels < 6.0F) {
                launchVelocity = system.circularOrbitVelocity(slingshotWorldPos_);
            } else {
                const glm::dvec2 primaryVel = system.bodies().empty()
                    ? glm::dvec2(0.0)
                    : system.bodies()[0].velocity;
                launchVelocity = primaryVel + glm::dvec2(
                    static_cast<double>(dx) * kSlingshotAuPerYearPerPixel,
                    static_cast<double>(-dy) * kSlingshotAuPerYearPerPixel);
            }

            const std::string bodyName = system.sandbox.name[0] != '\0'
                ? std::string(system.sandbox.name.data())
                : std::string("Astre libre");
            const double massSolar =
                static_cast<double>(system.sandbox.massEarthMasses) / kEarthMassesPerSolarMass;
            const double distAu = system.bodies().empty()
                ? 0.0
                : glm::length(slingshotWorldPos_ - system.bodies()[0].position);

            Body newBody{
                bodyName,
                massSolar > 0.05 ? "Etoile" : "Planete",
                massSolar,
                distAu,
                0.0,
                0.0,
                0.0,
                slingshotWorldPos_,
                launchVelocity,
                system.sandbox.color,
                system.sandbox.visualRadius,
                {}
            };
            const std::size_t newIndex = system.addBody(std::move(newBody));
            system.selectedBody = static_cast<int>(newIndex);
            isSlingshotDragging_ = false;
        }
        return;
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        isDragging_ = true;
        dragMoved_ = false;
        dragStartPos_ = io.MousePos;
    }

    if (isDragging_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const float dx = io.MousePos.x - dragStartPos_.x;
        const float dy = io.MousePos.y - dragStartPos_.y;
        if ((dx * dx + dy * dy) > 25.0F) {
            dragMoved_ = true;
        }
        if (dragMoved_ && (io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F)) {
            system.camera.followSelected = false;
            system.camera.panOffset.x += static_cast<double>(io.MouseDelta.x) / static_cast<double>(proj.maxRadius);
            system.camera.panOffset.y += static_cast<double>(io.MouseDelta.y) / static_cast<double>(proj.maxRadius);
        }
    }

    if (isDragging_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        if (!dragMoved_) {
            const auto& bodies = system.bodies();
            int bestIndex = -1;
            float bestDistSq = std::numeric_limits<float>::max();
            for (std::size_t i = 0; i < bodies.size(); ++i) {
                const ImVec2 screenPos = proj.mapPoint(bodies[i].position);
                const float dx = io.MousePos.x - screenPos.x;
                const float dy = io.MousePos.y - screenPos.y;
                const float distSq = dx * dx + dy * dy;
                const float hitRadius = std::max(bodies[i].visualRadius + 8.0F, 14.0F);
                if (distSq <= hitRadius * hitRadius && distSq < bestDistSq) {
                    bestDistSq = distSq;
                    bestIndex = static_cast<int>(i);
                }
            }
            if (bestIndex >= 0) {
                system.selectedBody = bestIndex;
            }
        }
        isDragging_ = false;
        dragMoved_ = false;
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

    const ViewportProjection proj = computeProjection(system, displaySize);

    if (system.showOrbitGuides) {
        for (std::size_t i = 1; i < bodies.size(); ++i) {
            const Body& body = bodies[i];
            if (body.semiMajorAxis <= 0.0 || body.type == "Etoile") {
                continue;
            }
            const bool isEarth = body.name == "Terre";
            const ImU32 guideColor = isEarth
                ? IM_COL32(80, 155, 255, 60)
                : IM_COL32(130, 155, 190, 32);

            auto sampleOrbit = [&](double anomaly) {
                const double r = body.semiMajorAxis * (1.0 - body.eccentricity * body.eccentricity)
                    / (1.0 + body.eccentricity * std::cos(anomaly));
                const double angle = body.periapsisAngle + anomaly;
                const glm::dvec2 worldPos = bodies[0].position
                    + glm::dvec2(std::cos(angle), std::sin(angle)) * r;
                return proj.mapPoint(worldPos);
            };

            ImVec2 previous = sampleOrbit(0.0);
            for (int segment = 1; segment <= 180; ++segment) {
                const double anomaly = 2.0 * kPi * segment / 180.0;
                const ImVec2 point = sampleOrbit(anomaly);
                draw->AddLine(previous, point, guideColor, 1.0F);
                previous = point;
            }
        }
    }

    if (system.showTrails) {
        for (std::size_t i = 0; i < bodies.size(); ++i) {
            const auto& trail = bodies[i].trail;
            if (trail.size() < 2) {
                continue;
            }
            for (std::size_t point = 1; point < trail.size(); ++point) {
                const float fade = static_cast<float>(point)
                    / static_cast<float>(trail.size());
                const int alpha = static_cast<int>(25.0F + fade * 145.0F);
                draw->AddLine(proj.mapPoint(trail[point - 1]), proj.mapPoint(trail[point]),
                              withAlpha(bodies[i].color, alpha),
                              i == static_cast<std::size_t>(system.selectedBody) ? 2.2F : 1.3F);
            }
        }
    }

    if (system.selectedBody >= 0 &&
        static_cast<std::size_t>(system.selectedBody) < bodies.size()) {
        const std::size_t index = static_cast<std::size_t>(system.selectedBody);
        const ImVec2 from = proj.mapPoint(bodies[index].position);

        if (system.showGravityVector && (index > 0 || bodies.size() > 1)) {
            const glm::dvec2 acceleration = system.acceleration(index);
            const double magnitude = glm::length(acceleration);
            if (magnitude > 0.0) {
                const glm::dvec2 direction = acceleration / magnitude;
                constexpr float arrowLengthPx = 46.0F;
                const ImVec2 to(from.x + static_cast<float>(direction.x) * arrowLengthPx,
                                from.y - static_cast<float>(direction.y) * arrowLengthPx);
                drawArrow(draw, from, to, IM_COL32(255, 93, 118, 245), 2.5F);
                draw->AddText(ImVec2(to.x + 6.0F, to.y - 10.0F),
                              IM_COL32(255, 144, 156, 255), "g");
            }
        }

        if (system.showVelocityVector && index > 0) {
            const glm::dvec2 relVelocity = bodies[index].velocity - bodies[0].velocity;
            const double speed = glm::length(relVelocity);
            if (speed > 0.0) {
                const glm::dvec2 direction = relVelocity / speed;
                constexpr float velocityArrowLengthPx = 54.0F;
                const ImVec2 to(from.x + static_cast<float>(direction.x) * velocityArrowLengthPx,
                                from.y - static_cast<float>(direction.y) * velocityArrowLengthPx);
                drawArrow(draw, from, to, IM_COL32(72, 232, 186, 245), 2.5F);
                draw->AddText(ImVec2(to.x + 6.0F, to.y - 10.0F),
                              IM_COL32(130, 245, 212, 255), "v");
            }
        }
    }

    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const ImVec2 point = proj.mapPoint(bodies[i].position);
        const float radius = bodies[i].visualRadius;
        if (static_cast<int>(i) == system.selectedBody) {
            draw->AddCircle(point, radius + 5.0F, IM_COL32(255, 255, 255, 180), 32, 1.4F);
        }
        if (bodies[i].type == "Etoile") {
            drawStarBody(draw, point, radius, bodies[i].color, time);
        } else {
            draw->AddCircleFilled(point, radius + 3.0F, withAlpha(bodies[i].color, 36), 32);
            draw->AddCircleFilled(point, radius, toImU32(bodies[i].color), 32);
            draw->AddCircle(point, radius, withAlpha(bodies[i].color, 220), 32, 1.0F);
        }
        draw->AddText(ImVec2(point.x + radius + 6.0F, point.y - 7.0F),
                      static_cast<int>(i) == system.selectedBody
                          ? IM_COL32(245, 249, 255, 255)
                          : (bodies[i].type == "Etoile"
                                 ? toImU32(bodies[i].color)
                                 : IM_COL32(150, 169, 195, 205)),
                      bodies[i].name.c_str());
    }

    if (isSlingshotDragging_) {
        draw->AddCircleFilled(slingshotStartScreen_, system.sandbox.visualRadius,
                              withAlpha(system.sandbox.color, 180), 24);
        draw->AddCircle(slingshotStartScreen_, system.sandbox.visualRadius + 4.0F,
                        IM_COL32(255, 255, 255, 200), 24, 1.3F);
        const float dx = slingshotCurrentScreen_.x - slingshotStartScreen_.x;
        const float dy = slingshotCurrentScreen_.y - slingshotStartScreen_.y;
        const float dragLen = std::sqrt(dx * dx + dy * dy);
        if (dragLen >= 6.0F && !system.sandbox.autoCircularOrbit) {
            drawArrow(draw, slingshotStartScreen_, slingshotCurrentScreen_,
                      IM_COL32(95, 224, 255, 240), 2.0F);
            const double speedKmS = static_cast<double>(dragLen)
                * kSlingshotAuPerYearPerPixel * kKilometersPerAuPerYear;
            char label[64];
            std::snprintf(label, sizeof(label), "%.1f km/s", speedKmS);
            draw->AddText(ImVec2(slingshotCurrentScreen_.x + 8.0F, slingshotCurrentScreen_.y - 12.0F),
                          IM_COL32(180, 245, 255, 255), label);
        } else {
            draw->AddText(ImVec2(slingshotStartScreen_.x + 12.0F, slingshotStartScreen_.y - 12.0F),
                          IM_COL32(180, 245, 255, 255), "Orbite circulaire auto");
        }
    }

    const char* footerText = system.sandbox.slingshotActive
        ? "MODE BAC A SABLE: CLIC-GLISSER POUR LANCER UN ASTRE"
        : (system.camera.scaleMode == ScaleMode::Logarithmic
               ? "ECHELLE LOGARITHMIQUE  |  CLIC: SELECTION  |  GLISSER: PAN"
               : "ECHELLE LINEAIRE  |  CLIC: SELECTION  |  GLISSER: PAN");
    draw->AddText(ImVec2(displaySize.x - 430.0F, displaySize.y - 28.0F),
                  system.sandbox.slingshotActive
                      ? IM_COL32(120, 235, 255, 225)
                      : IM_COL32(129, 150, 181, 190),
                  footerText);
}

ImU32 SolarRenderer::toImU32(Color color) {
    return IM_COL32(color.r, color.g, color.b, color.a);
}

ImU32 SolarRenderer::withAlpha(Color color, int alpha) {
    return IM_COL32(color.r, color.g, color.b, std::clamp(alpha, 0, 255));
}

void SolarRenderer::drawStarBody(ImDrawList* draw, const ImVec2& center, float radius,
                                 Color color, double time) {
    const float pulse = 1.0F + 0.035F * static_cast<float>(std::sin(time * 2.0));
    draw->AddCircleFilled(center, radius * 2.0F * pulse, withAlpha(color, 26), 48);
    draw->AddCircleFilled(center, radius * 1.5F * pulse, withAlpha(color, 45), 48);
    draw->AddCircleFilled(center, radius * pulse, toImU32(color), 48);
    draw->AddCircleFilled(ImVec2(center.x - radius * 0.28F, center.y - radius * 0.28F),
                          radius * 0.35F, IM_COL32(255, 248, 225, 225), 24);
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
