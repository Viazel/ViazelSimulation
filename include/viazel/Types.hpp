#pragma once

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <deque>
#include <string>

namespace viazel {

inline constexpr int kInitialWindowWidth = 1440;
inline constexpr int kInitialWindowHeight = 900;
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kGravitationalConstant = 4.0 * kPi * kPi;
inline constexpr double kSecondsPerDay = 86400.0;
inline constexpr double kDaysPerYear = 365.256363004;
inline constexpr double kSecondsPerYear = kDaysPerYear * kSecondsPerDay;
inline constexpr double kKilometersPerAuPerYear = 4.74047;
inline constexpr double kEarthMassesPerSolarMass = 332946.0;
inline constexpr float kLeftPanelWidth = 330.0F;
inline constexpr float kMinZoom = 0.25F;
inline constexpr float kMaxZoom = 25.0F;

enum class ScaleMode {
    Logarithmic,
    Linear
};

enum class SimulationPreset {
    SolarSystemFull,
    InnerSolarSystem,
    BinaryStar,
    CometEncounter
};

struct CameraState {
    float zoom = 1.0F;
    glm::dvec2 panOffset{0.0, 0.0};
    ScaleMode scaleMode = ScaleMode::Logarithmic;
    bool followSelected = false;

    void recenter() {
        panOffset = glm::dvec2(0.0, 0.0);
        followSelected = false;
    }
};

struct Color {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;

    constexpr bool operator==(const Color&) const = default;
};

struct SandboxDraft {
    bool slingshotActive = false;
    bool autoCircularOrbit = false;
    std::array<char, 32> name{{"Astre libre"}};
    float massEarthMasses = 1.0F;
    float visualRadius = 5.5F;
    Color color{120, 235, 255, 255};
};

struct Body {
    std::string name;
    std::string type;
    double mass = 0.0;
    double semiMajorAxis = 0.0;
    double eccentricity = 0.0;
    double periapsisAngle = 0.0;
    double initialAnomaly = 0.0;
    glm::dvec2 position{0.0};
    glm::dvec2 velocity{0.0};
    Color color{};
    float visualRadius = 5.0F;
    std::deque<glm::dvec2> trail;
    bool hasRings = false;
};

struct Star {
    float x = 0.0F;
    float y = 0.0F;
    float radius = 1.0F;
    float brightness = 0.5F;
};

} // namespace viazel
