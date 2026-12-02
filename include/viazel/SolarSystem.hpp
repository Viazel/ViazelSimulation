#pragma once

#include "viazel/Types.hpp"

#include <cstddef>
#include <vector>

namespace viazel {

struct TelemetryHistory {
    int trackedBody = -1;
    std::vector<float> distanceAu;
    std::vector<float> speedKmS;
    std::vector<float> energyDriftPpm;

    void clear() {
        distanceAu.clear();
        speedKmS.clear();
        energyDriftPpm.clear();
    }
};

std::vector<Body> makeSolarSystem();
std::vector<Body> makePresetSystem(SimulationPreset preset);
glm::dvec2 accelerationOn(const std::vector<Body>& bodies, std::size_t bodyIndex,
                          double gravityMultiplier = 1.0);

class SolarSystem {
public:
    SolarSystem();

    void reset();
    void setPreset(SimulationPreset preset);
    SimulationPreset preset() const { return preset_; }

    void update(double realDeltaSeconds);
    void stepDays(double days);
    void resetTrails();
    void resetEnergyBaseline();

    std::size_t addBody(Body body);
    bool removeBody(std::size_t index);
    glm::dvec2 circularOrbitVelocity(const glm::dvec2& position) const;

    const std::vector<Body>& bodies() const { return bodies_; }
    const TelemetryHistory& telemetry() const { return telemetry_; }
    double simulationYears() const { return simulationYears_; }

    double orbitalPeriodYears(const Body& body) const;
    glm::dvec2 acceleration(std::size_t index) const;
    double distanceToPrimaryAu(std::size_t index) const;
    double relativeSpeedKmPerS(std::size_t index) const;

    double kineticEnergy() const;
    double potentialEnergy() const;
    double totalEnergy() const;
    double angularMomentum() const;
    double relativeEnergyDriftPpm() const;
    double specificOrbitalEnergy(std::size_t index) const;
    double osculatingSemiMajorAxisAu(std::size_t index) const;
    double osculatingEccentricity(std::size_t index) const;

    bool paused = false;
    bool reverseTime = false;
    bool showTrails = true;
    bool showOrbitGuides = true;
    bool showPolarGrid = false;
    bool showGravityVector = true;
    bool showVelocityVector = false;
    bool enableCollisions = false;
    bool hideControlPanel = false;
    double gravityMultiplier = 1.0;
    float daysPerSecond = 45.0F;
    int selectedBody = 3;
    CameraState camera{};
    SandboxDraft sandbox{};

private:
    void advanceYears(double yearsToAdvance);
    void integrate(double dt);
    void resolveCollisions();
    void addTrailPoint();
    void recordTelemetrySample();

    SimulationPreset preset_ = SimulationPreset::SolarSystemFull;
    std::vector<Body> bodies_;
    double simulationYears_ = 0.0;
    double trailTimer_ = 0.0;
    double telemetryTimer_ = 0.0;
    double initialTotalEnergy_ = 0.0;
    TelemetryHistory telemetry_{};
};

} // namespace viazel
