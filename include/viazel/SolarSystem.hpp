#pragma once

#include "viazel/Types.hpp"

#include <cstddef>
#include <vector>

namespace viazel {

std::vector<Body> makeSolarSystem();
glm::dvec2 accelerationOn(const std::vector<Body>& bodies, std::size_t bodyIndex);

class SolarSystem {
public:
    SolarSystem();

    void reset();
    void update(double realDeltaSeconds);
    void resetTrails();

    const std::vector<Body>& bodies() const { return bodies_; }
    double simulationYears() const { return simulationYears_; }

    double orbitalPeriodYears(const Body& body) const;
    glm::dvec2 acceleration(std::size_t index) const;
    double distanceToPrimaryAu(std::size_t index) const;
    double relativeSpeedKmPerS(std::size_t index) const;

    double kineticEnergy() const;
    double potentialEnergy() const;
    double totalEnergy() const;
    double angularMomentum() const;

    bool paused = false;
    bool showTrails = true;
    bool showOrbitGuides = true;
    bool showGravityVector = true;
    bool showVelocityVector = false;
    float daysPerSecond = 45.0F;
    int selectedBody = 3;
    CameraState camera{};

private:
    void integrate(double dt);
    void addTrailPoint();

    std::vector<Body> bodies_;
    double simulationYears_ = 0.0;
    double trailTimer_ = 0.0;
};

} // namespace viazel
