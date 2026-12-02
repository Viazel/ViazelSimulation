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
constexpr double kTelemetrySampleIntervalYears = 0.015;
constexpr std::size_t kMaxTrailPoints = 900;
constexpr std::size_t kMaxTelemetryPoints = 180;

struct PlanetData {
    const char* name;
    const char* type;
    double mass;
    double axis;
    double eccentricity;
    double periapsisAngle;
    double anomaly;
    Color color;
    float radius;
    bool hasRings = false;
};

Body makeKeplerBody(const PlanetData& planet, double primaryMass) {
    const double p = planet.axis * (1.0 - planet.eccentricity * planet.eccentricity);
    const double radius = p / (1.0 + planet.eccentricity * std::cos(planet.anomaly));
    const double mu = kGravitationalConstant * (primaryMass + planet.mass);
    const double radialSpeed = std::sqrt(mu / p) * planet.eccentricity
        * std::sin(planet.anomaly);
    const double tangentialSpeed = std::sqrt(mu / p)
        * (1.0 + planet.eccentricity * std::cos(planet.anomaly));
    const double longitude = planet.periapsisAngle + planet.anomaly;
    const glm::dvec2 radial(std::cos(longitude), std::sin(longitude));
    const glm::dvec2 tangent(-radial.y, radial.x);

    return Body{planet.name, planet.type, planet.mass, planet.axis, planet.eccentricity,
                planet.periapsisAngle, planet.anomaly, radial * radius,
                radial * radialSpeed + tangent * tangentialSpeed,
                planet.color, planet.radius, {}, planet.hasRings};
}

void recenterBarycenter(std::vector<Body>& bodies) {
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
}

void pushSample(std::vector<float>& series, float value, std::size_t maxPoints) {
    series.push_back(value);
    if (series.size() > maxPoints) {
        series.erase(series.begin());
    }
}

constexpr std::array<PlanetData, 8> kSolarPlanets = {{
    {"Mercure", "Planete", 1.6601e-7, 0.387098, 0.2056, 0.2, 1.3,
     Color{184, 164, 151, 255}, 4.0F},
    {"Venus", "Planete", 2.4478e-6, 0.723332, 0.0068, 2.2, 4.7,
     Color{238, 187, 111, 255}, 6.0F},
    {"Terre", "Planete", 3.0035e-6, 1.000000, 0.0167, 4.1, 0.7,
     Color{80, 155, 255, 255}, 6.5F},
    {"Mars", "Planete", 3.2272e-7, 1.523679, 0.0934, 0.7, 3.4,
     Color{244, 106, 77, 255}, 5.2F},
    {"Jupiter", "Planete", 9.5458e-4, 5.20260, 0.0489, 1.1, 5.1,
     Color{222, 174, 133, 255}, 10.0F},
    {"Saturne", "Planete", 2.8581e-4, 9.55491, 0.0565, 3.8, 2.5,
     Color{235, 213, 147, 255}, 8.5F, true},
    {"Uranus", "Planete", 4.3662e-5, 19.2184, 0.0463, 5.3, 4.1,
     Color{135, 223, 225, 255}, 7.0F, true},
    {"Neptune", "Planete", 5.1514e-5, 30.1104, 0.0095, 2.9, 0.2,
     Color{93, 125, 255, 255}, 7.0F}
}};

} // namespace

std::vector<Body> makeSolarSystem() {
    return makePresetSystem(SimulationPreset::SolarSystemFull);
}

std::vector<Body> makePresetSystem(SimulationPreset preset) {
    constexpr Color sunColor{255, 195, 76, 255};
    std::vector<Body> bodies;

    if (preset == SimulationPreset::SolarSystemFull) {
        bodies.reserve(9);
        bodies.push_back({"Soleil", "Etoile", 1.0, 0.0, 0.0, 0.0, 0.0,
                          glm::dvec2(0.0), glm::dvec2(0.0), sunColor, 14.0F, {}});
        for (const PlanetData& planet : kSolarPlanets) {
            bodies.push_back(makeKeplerBody(planet, 1.0));
        }
    } else if (preset == SimulationPreset::InnerSolarSystem) {
        bodies.reserve(5);
        bodies.push_back({"Soleil", "Etoile", 1.0, 0.0, 0.0, 0.0, 0.0,
                          glm::dvec2(0.0), glm::dvec2(0.0), sunColor, 14.0F, {}});
        for (std::size_t i = 0; i < 4; ++i) {
            bodies.push_back(makeKeplerBody(kSolarPlanets[i], 1.0));
        }
    } else if (preset == SimulationPreset::BinaryStar) {
        constexpr double mA = 0.72;
        constexpr double mB = 0.48;
        constexpr double separation = 0.55;
        const double totalStarMass = mA + mB;
        const double relSpeed = std::sqrt(kGravitationalConstant * totalStarMass / separation);
        const double rA = separation * (mB / totalStarMass);
        const double rB = separation * (mA / totalStarMass);
        const double vA = relSpeed * (mB / totalStarMass);
        const double vB = relSpeed * (mA / totalStarMass);

        bodies.push_back({"Alpha", "Etoile", mA, rA, 0.0, 0.0, 0.0,
                          glm::dvec2(-rA, 0.0), glm::dvec2(0.0, -vA),
                          Color{255, 198, 84, 255}, 13.0F, {}});
        bodies.push_back({"Beta", "Etoile", mB, rB, 0.0, 0.0, 0.0,
                          glm::dvec2(rB, 0.0), glm::dvec2(0.0, vB),
                          Color{135, 196, 255, 255}, 10.5F, {}});

        const PlanetData innerCircumbinary{"Kepler-b", "Planete", 3.0e-5, 2.2, 0.03, 0.4, 1.2,
                                           Color{104, 224, 192, 255}, 6.5F};
        const PlanetData outerCircumbinary{"Kepler-c", "Planete", 4.0e-4, 4.8, 0.05, 2.1, 4.0,
                                           Color{230, 148, 120, 255}, 8.5F};
        bodies.push_back(makeKeplerBody(innerCircumbinary, totalStarMass));
        bodies.push_back(makeKeplerBody(outerCircumbinary, totalStarMass));
    } else if (preset == SimulationPreset::CometEncounter) {
        bodies.reserve(7);
        bodies.push_back({"Soleil", "Etoile", 1.0, 0.0, 0.0, 0.0, 0.0,
                          glm::dvec2(0.0), glm::dvec2(0.0), sunColor, 14.0F, {}});
        for (std::size_t i = 0; i < 5; ++i) {
            bodies.push_back(makeKeplerBody(kSolarPlanets[i], 1.0));
        }
        const PlanetData comet{"Comete-X", "Comete", 1.0e-11, 3.8, 0.86, 0.8, 2.3,
                               Color{140, 240, 255, 255}, 4.5F};
        bodies.push_back(makeKeplerBody(comet, 1.0));
    }

    recenterBarycenter(bodies);
    return bodies;
}

glm::dvec2 accelerationOn(const std::vector<Body>& bodies, std::size_t bodyIndex,
                          double gravityMultiplier) {
    glm::dvec2 acceleration(0.0);
    const glm::dvec2 position = bodies[bodyIndex].position;
    const double gEffective = kGravitationalConstant * gravityMultiplier;
    for (std::size_t otherIndex = 0; otherIndex < bodies.size(); ++otherIndex) {
        if (bodyIndex == otherIndex) {
            continue;
        }
        const glm::dvec2 displacement = bodies[otherIndex].position - position;
        const double distanceSquared = glm::dot(displacement, displacement) + kSofteningSquared;
        acceleration += gEffective * bodies[otherIndex].mass
            * displacement / (distanceSquared * std::sqrt(distanceSquared));
    }
    return acceleration;
}

SolarSystem::SolarSystem()
    : bodies_(makePresetSystem(preset_)) {
    resetTrails();
    resetEnergyBaseline();
    recordTelemetrySample();
}

void SolarSystem::reset() {
    bodies_ = makePresetSystem(preset_);
    simulationYears_ = 0.0;
    trailTimer_ = 0.0;
    telemetryTimer_ = 0.0;
    if (selectedBody >= static_cast<int>(bodies_.size())) {
        selectedBody = bodies_.empty() ? 0 : static_cast<int>(bodies_.size()) - 1;
    }
    resetTrails();
    telemetry_.clear();
    telemetry_.trackedBody = selectedBody;
    resetEnergyBaseline();
    recordTelemetrySample();
}

void SolarSystem::setPreset(SimulationPreset preset) {
    preset_ = preset;
    if (preset == SimulationPreset::BinaryStar) {
        selectedBody = 2;
    } else if (preset == SimulationPreset::CometEncounter) {
        selectedBody = 6;
    } else {
        selectedBody = 3;
    }
    reset();
}

void SolarSystem::update(double realDeltaSeconds) {
    if (paused || realDeltaSeconds <= 0.0) {
        return;
    }
    const double sign = reverseTime ? -1.0 : 1.0;
    const double yearsToAdvance =
        sign * realDeltaSeconds * static_cast<double>(daysPerSecond) / kDaysPerYear;
    advanceYears(yearsToAdvance);
}

void SolarSystem::stepDays(double days) {
    const double sign = reverseTime ? -1.0 : 1.0;
    advanceYears(sign * days / kDaysPerYear);
    recordTelemetrySample();
}

void SolarSystem::advanceYears(double yearsToAdvance) {
    const double absYears = std::abs(yearsToAdvance);
    if (absYears <= 0.0) {
        return;
    }
    const int steps = std::max(1, static_cast<int>(std::ceil(absYears / kMaxIntegrationStepYears)));
    const double step = yearsToAdvance / static_cast<double>(steps);

    for (int i = 0; i < steps; ++i) {
        integrate(step);
        if (enableCollisions) {
            resolveCollisions();
        }
    }
    simulationYears_ += yearsToAdvance;

    trailTimer_ += absYears;
    while (trailTimer_ >= kTrailSampleIntervalYears) {
        addTrailPoint();
        trailTimer_ -= kTrailSampleIntervalYears;
    }

    if (telemetry_.trackedBody != selectedBody) {
        telemetry_.clear();
        telemetry_.trackedBody = selectedBody;
        recordTelemetrySample();
    }
    telemetryTimer_ += absYears;
    while (telemetryTimer_ >= kTelemetrySampleIntervalYears) {
        recordTelemetrySample();
        telemetryTimer_ -= kTelemetrySampleIntervalYears;
    }
}

void SolarSystem::resetTrails() {
    for (Body& body : bodies_) {
        body.trail.clear();
        body.trail.push_back(body.position);
    }
}

void SolarSystem::resetEnergyBaseline() {
    initialTotalEnergy_ = totalEnergy();
}

std::size_t SolarSystem::addBody(Body body) {
    body.trail.clear();
    body.trail.push_back(body.position);
    bodies_.push_back(std::move(body));
    resetEnergyBaseline();
    return bodies_.size() - 1;
}

bool SolarSystem::removeBody(std::size_t index) {
    if (bodies_.size() <= 1 || index >= bodies_.size()) {
        return false;
    }
    bodies_.erase(bodies_.begin() + static_cast<std::ptrdiff_t>(index));
    if (selectedBody >= static_cast<int>(bodies_.size())) {
        selectedBody = static_cast<int>(bodies_.size()) - 1;
    } else if (selectedBody > static_cast<int>(index)) {
        --selectedBody;
    }
    telemetry_.clear();
    telemetry_.trackedBody = selectedBody;
    resetEnergyBaseline();
    return true;
}

glm::dvec2 SolarSystem::circularOrbitVelocity(const glm::dvec2& position) const {
    if (bodies_.empty()) {
        return glm::dvec2(0.0);
    }
    const glm::dvec2 rel = position - bodies_[0].position;
    const double distance = glm::length(rel);
    if (distance < 1e-6) {
        return bodies_[0].velocity;
    }
    const double mu = kGravitationalConstant * gravityMultiplier * bodies_[0].mass;
    const double speed = std::sqrt(mu / distance);
    const glm::dvec2 tangent(-rel.y / distance, rel.x / distance);
    return bodies_[0].velocity + tangent * speed;
}

double SolarSystem::orbitalPeriodYears(const Body& body) const {
    if (body.semiMajorAxis <= 0.0 || bodies_.empty()) {
        return 0.0;
    }
    const double primaryMass = (preset_ == SimulationPreset::BinaryStar && bodies_.size() >= 2)
        ? (bodies_[0].mass + bodies_[1].mass)
        : bodies_[0].mass;
    return std::sqrt(std::pow(body.semiMajorAxis, 3.0)
                     / (std::max(1e-12, primaryMass + body.mass) * gravityMultiplier));
}

glm::dvec2 SolarSystem::acceleration(std::size_t index) const {
    if (index >= bodies_.size()) {
        return glm::dvec2(0.0);
    }
    return accelerationOn(bodies_, index, gravityMultiplier);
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
    const double gEffective = kGravitationalConstant * gravityMultiplier;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies_.size(); ++j) {
            const glm::dvec2 diff = bodies_[j].position - bodies_[i].position;
            const double dist = std::sqrt(glm::dot(diff, diff) + kSofteningSquared);
            potential -= gEffective * bodies_[i].mass * bodies_[j].mass / dist;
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

double SolarSystem::relativeEnergyDriftPpm() const {
    const double denom = std::abs(initialTotalEnergy_);
    if (denom < 1e-18) {
        return 0.0;
    }
    return ((totalEnergy() - initialTotalEnergy_) / denom) * 1.0e6;
}

double SolarSystem::specificOrbitalEnergy(std::size_t index) const {
    if (bodies_.empty() || index == 0 || index >= bodies_.size()) {
        return 0.0;
    }
    const glm::dvec2 r = bodies_[index].position - bodies_[0].position;
    const glm::dvec2 v = bodies_[index].velocity - bodies_[0].velocity;
    const double dist = glm::length(r);
    if (dist < 1e-12) {
        return 0.0;
    }
    const double mu = kGravitationalConstant * gravityMultiplier * (bodies_[0].mass + bodies_[index].mass);
    return 0.5 * glm::dot(v, v) - mu / dist;
}

double SolarSystem::osculatingSemiMajorAxisAu(std::size_t index) const {
    const double eps = specificOrbitalEnergy(index);
    if (eps >= -1e-12 || bodies_.empty() || index == 0 || index >= bodies_.size()) {
        return 0.0;
    }
    const double mu = kGravitationalConstant * gravityMultiplier * (bodies_[0].mass + bodies_[index].mass);
    return -mu / (2.0 * eps);
}

double SolarSystem::osculatingEccentricity(std::size_t index) const {
    if (bodies_.empty() || index == 0 || index >= bodies_.size()) {
        return 0.0;
    }
    const glm::dvec2 r = bodies_[index].position - bodies_[0].position;
    const glm::dvec2 v = bodies_[index].velocity - bodies_[0].velocity;
    const double dist = glm::length(r);
    if (dist < 1e-12) {
        return 0.0;
    }
    const double mu = kGravitationalConstant * gravityMultiplier * (bodies_[0].mass + bodies_[index].mass);
    if (mu <= 0.0) {
        return 0.0;
    }
    const double h = r.x * v.y - r.y * v.x;
    const glm::dvec2 vCrossH(v.y * h, -v.x * h);
    const glm::dvec2 eccVec = vCrossH / mu - (r / dist);
    return glm::length(eccVec);
}

void SolarSystem::integrate(double dt) {
    std::vector<glm::dvec2> oldAccelerations;
    oldAccelerations.reserve(bodies_.size());
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        oldAccelerations.push_back(accelerationOn(bodies_, i, gravityMultiplier));
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        bodies_[i].position += bodies_[i].velocity * dt
            + 0.5 * oldAccelerations[i] * dt * dt;
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        const glm::dvec2 newAcceleration = accelerationOn(bodies_, i, gravityMultiplier);
        bodies_[i].velocity += 0.5 * (oldAccelerations[i] + newAcceleration) * dt;
    }
}

void SolarSystem::resolveCollisions() {
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies_.size();) {
            const double threshold = 0.0025 * static_cast<double>(bodies_[i].visualRadius + bodies_[j].visualRadius);
            const double distance = glm::length(bodies_[j].position - bodies_[i].position);
            if (distance <= threshold) {
                std::size_t survivor = i;
                std::size_t absorbed = j;
                if (bodies_[j].mass > bodies_[i].mass) {
                    survivor = j;
                    absorbed = i;
                }
                const double combinedMass = bodies_[survivor].mass + bodies_[absorbed].mass;
                if (combinedMass > 0.0) {
                    bodies_[survivor].position =
                        (bodies_[survivor].position * bodies_[survivor].mass
                         + bodies_[absorbed].position * bodies_[absorbed].mass) / combinedMass;
                    bodies_[survivor].velocity =
                        (bodies_[survivor].velocity * bodies_[survivor].mass
                         + bodies_[absorbed].velocity * bodies_[absorbed].mass) / combinedMass;
                    bodies_[survivor].mass = combinedMass;
                }
                const float r1 = bodies_[survivor].visualRadius;
                const float r2 = bodies_[absorbed].visualRadius;
                bodies_[survivor].visualRadius = std::min(22.0F, std::cbrt(r1 * r1 * r1 + r2 * r2 * r2));

                if (selectedBody == static_cast<int>(absorbed)) {
                    selectedBody = static_cast<int>(survivor);
                }
                bodies_.erase(bodies_.begin() + static_cast<std::ptrdiff_t>(absorbed));
                if (selectedBody > static_cast<int>(absorbed)) {
                    --selectedBody;
                }
                if (absorbed == i) {
                    break;
                }
            } else {
                ++j;
            }
        }
    }
}

void SolarSystem::addTrailPoint() {
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        if (i == 0 && preset_ != SimulationPreset::BinaryStar) {
            continue;
        }
        Body& body = bodies_[i];
        if (body.mass > 0.0) {
            body.trail.push_back(body.position);
            while (body.trail.size() > kMaxTrailPoints) {
                body.trail.pop_front();
            }
        }
    }
}

void SolarSystem::recordTelemetrySample() {
    if (selectedBody < 0 || static_cast<std::size_t>(selectedBody) >= bodies_.size()) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(selectedBody);
    pushSample(telemetry_.distanceAu, static_cast<float>(distanceToPrimaryAu(idx)), kMaxTelemetryPoints);
    pushSample(telemetry_.speedKmS, static_cast<float>(relativeSpeedKmPerS(idx)), kMaxTelemetryPoints);
    pushSample(telemetry_.energyDriftPpm, static_cast<float>(relativeEnergyDriftPpm()), kMaxTelemetryPoints);
}

} // namespace viazel
