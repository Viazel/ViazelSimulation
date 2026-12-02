#include "viazel/SolarSystem.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace viazel {

namespace {

constexpr double kSofteningSquared = 1e-12;
constexpr double kMaxIntegrationStepYears = 0.0007;
constexpr double kTrailSampleIntervalYears = 0.004;
constexpr std::size_t kMaxTrailPoints = 900;

} // namespace

std::vector<Body> makeSolarSystem() {
    constexpr Color sunColor{255, 195, 76, 255};
    std::vector<Body> bodies;
    bodies.reserve(9);
    bodies.push_back({"Soleil", "Etoile", 1.0, 0.0, 0.0, 0.0, 0.0,
                      glm::dvec2(0.0), glm::dvec2(0.0), sunColor, 14.0F, {}});

    struct PlanetData {
        const char* name;
        double mass;
        double axis;
        double eccentricity;
        double periapsisAngle;
        double anomaly;
        Color color;
        float radius;
    };

    const std::array<PlanetData, 8> planets = {{
        {"Mercure", 1.6601e-7, 0.387098, 0.2056, 0.2, 1.3,
         Color{184, 164, 151, 255}, 4.0F},
        {"Venus", 2.4478e-6, 0.723332, 0.0068, 2.2, 4.7,
         Color{238, 187, 111, 255}, 6.0F},
        {"Terre", 3.0035e-6, 1.000000, 0.0167, 4.1, 0.7,
         Color{80, 155, 255, 255}, 6.5F},
        {"Mars", 3.2272e-7, 1.523679, 0.0934, 0.7, 3.4,
         Color{244, 106, 77, 255}, 5.2F},
        {"Jupiter", 9.5458e-4, 5.20260, 0.0489, 1.1, 5.1,
         Color{222, 174, 133, 255}, 10.0F},
        {"Saturne", 2.8581e-4, 9.55491, 0.0565, 3.8, 2.5,
         Color{235, 213, 147, 255}, 8.5F},
        {"Uranus", 4.3662e-5, 19.2184, 0.0463, 5.3, 4.1,
         Color{135, 223, 225, 255}, 7.0F},
        {"Neptune", 5.1514e-5, 30.1104, 0.0095, 2.9, 0.2,
         Color{93, 125, 255, 255}, 7.0F}
    }};

    for (const PlanetData& planet : planets) {
        const double p = planet.axis * (1.0 - planet.eccentricity * planet.eccentricity);
        const double radius = p / (1.0 + planet.eccentricity * std::cos(planet.anomaly));
        const double mu = kGravitationalConstant * (1.0 + planet.mass);
        const double radialSpeed = std::sqrt(mu / p) * planet.eccentricity
            * std::sin(planet.anomaly);
        const double tangentialSpeed = std::sqrt(mu / p)
            * (1.0 + planet.eccentricity * std::cos(planet.anomaly));
        const double longitude = planet.periapsisAngle + planet.anomaly;
        const glm::dvec2 radial(std::cos(longitude), std::sin(longitude));
        const glm::dvec2 tangent(-radial.y, radial.x);

        Body body{planet.name, "Planete", planet.mass, planet.axis, planet.eccentricity,
                  planet.periapsisAngle, planet.anomaly, radial * radius,
                  radial * radialSpeed + tangent * tangentialSpeed,
                  planet.color, planet.radius, {}};
        bodies.push_back(std::move(body));
    }

    glm::dvec2 centerOfMass(0.0);
    glm::dvec2 totalMomentum(0.0);
    double totalMass = 0.0;
    for (const Body& body : bodies) {
        centerOfMass += body.position * body.mass;
        totalMomentum += body.velocity * body.mass;
        totalMass += body.mass;
    }
    if (totalMass > 0.0) {
        centerOfMass /= totalMass;
        totalMomentum /= totalMass;
        for (Body& body : bodies) {
            body.position -= centerOfMass;
            body.velocity -= totalMomentum;
        }
    }
    return bodies;
}

glm::dvec2 accelerationOn(const std::vector<Body>& bodies, std::size_t bodyIndex) {
    glm::dvec2 acceleration(0.0);
    const glm::dvec2 position = bodies[bodyIndex].position;
    for (std::size_t otherIndex = 0; otherIndex < bodies.size(); ++otherIndex) {
        if (bodyIndex == otherIndex) {
            continue;
        }
        const glm::dvec2 displacement = bodies[otherIndex].position - position;
        const double distanceSquared = glm::dot(displacement, displacement) + kSofteningSquared;
        acceleration += kGravitationalConstant * bodies[otherIndex].mass
            * displacement / (distanceSquared * std::sqrt(distanceSquared));
    }
    return acceleration;
}

SolarSystem::SolarSystem()
    : bodies_(makeSolarSystem()) {
    resetTrails();
}

void SolarSystem::reset() {
    bodies_ = makeSolarSystem();
    simulationYears_ = 0.0;
    trailTimer_ = 0.0;
    if (selectedBody >= static_cast<int>(bodies_.size())) {
        selectedBody = bodies_.empty() ? 0 : static_cast<int>(bodies_.size()) - 1;
    }
    resetTrails();
}

void SolarSystem::update(double realDeltaSeconds) {
    if (paused || realDeltaSeconds <= 0.0) {
        return;
    }
    const double yearsToAdvance = realDeltaSeconds * static_cast<double>(daysPerSecond) / kDaysPerYear;
    const int steps = std::max(1, static_cast<int>(std::ceil(yearsToAdvance / kMaxIntegrationStepYears)));
    const double step = yearsToAdvance / static_cast<double>(steps);

    for (int i = 0; i < steps; ++i) {
        integrate(step);
    }
    simulationYears_ += yearsToAdvance;

    trailTimer_ += yearsToAdvance;
    while (trailTimer_ >= kTrailSampleIntervalYears) {
        addTrailPoint();
        trailTimer_ -= kTrailSampleIntervalYears;
    }
}

void SolarSystem::resetTrails() {
    for (Body& body : bodies_) {
        body.trail.clear();
        body.trail.push_back(body.position);
    }
}

double SolarSystem::orbitalPeriodYears(const Body& body) const {
    if (body.semiMajorAxis <= 0.0) {
        return 0.0;
    }
    return std::sqrt(std::pow(body.semiMajorAxis, 3.0) / (1.0 + body.mass));
}

glm::dvec2 SolarSystem::acceleration(std::size_t index) const {
    if (index >= bodies_.size()) {
        return glm::dvec2(0.0);
    }
    return accelerationOn(bodies_, index);
}

double SolarSystem::distanceToPrimaryAu(std::size_t index) const {
    if (bodies_.empty() || index >= bodies_.size()) {
        return 0.0;
    }
    return glm::length(bodies_[index].position - bodies_[0].position);
}

double SolarSystem::relativeSpeedKmPerS(std::size_t index) const {
    if (bodies_.empty() || index >= bodies_.size()) {
        return 0.0;
    }
    return glm::length(bodies_[index].velocity - bodies_[0].velocity) * kKilometersPerAuPerYear;
}

double SolarSystem::kineticEnergy() const {
    double kinetic = 0.0;
    for (const Body& body : bodies_) {
        kinetic += 0.5 * body.mass * glm::dot(body.velocity, body.velocity);
    }
    return kinetic;
}

double SolarSystem::potentialEnergy() const {
    double potential = 0.0;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies_.size(); ++j) {
            const glm::dvec2 diff = bodies_[j].position - bodies_[i].position;
            const double dist = std::sqrt(glm::dot(diff, diff) + kSofteningSquared);
            potential -= kGravitationalConstant * bodies_[i].mass * bodies_[j].mass / dist;
        }
    }
    return potential;
}

double SolarSystem::totalEnergy() const {
    return kineticEnergy() + potentialEnergy();
}

double SolarSystem::angularMomentum() const {
    double total = 0.0;
    for (const Body& body : bodies_) {
        total += body.mass * (body.position.x * body.velocity.y - body.position.y * body.velocity.x);
    }
    return total;
}

void SolarSystem::integrate(double dt) {
    std::vector<glm::dvec2> oldAccelerations;
    oldAccelerations.reserve(bodies_.size());
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        oldAccelerations.push_back(accelerationOn(bodies_, i));
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        bodies_[i].position += bodies_[i].velocity * dt
            + 0.5 * oldAccelerations[i] * dt * dt;
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        const glm::dvec2 newAcceleration = accelerationOn(bodies_, i);
        bodies_[i].velocity += 0.5 * (oldAccelerations[i] + newAcceleration) * dt;
    }
}

void SolarSystem::addTrailPoint() {
    for (std::size_t i = 1; i < bodies_.size(); ++i) {
        Body& body = bodies_[i];
        if (body.mass > 0.0) {
            body.trail.push_back(body.position);
            while (body.trail.size() > kMaxTrailPoints) {
                body.trail.pop_front();
            }
        }
    }
}

} // namespace viazel
