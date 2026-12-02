#include "viazel/SolarSystem.hpp"

#include <glm/glm.hpp>

#include <cmath>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << "\n";
        ++failures;
    }
}

void testInitialBarycenterAndMomentum() {
    viazel::SolarSystem system;
    const auto& bodies = system.bodies();
    expect(bodies.size() == 9, "Solar system should initialize with 9 bodies");

    glm::dvec2 com(0.0);
    glm::dvec2 momentum(0.0);
    double totalMass = 0.0;
    for (const viazel::Body& body : bodies) {
        com += body.position * body.mass;
        momentum += body.velocity * body.mass;
        totalMass += body.mass;
    }
    com /= totalMass;
    expect(glm::length(com) < 1e-12, "Center of mass should start at origin");
    expect(glm::length(momentum) < 1e-12, "Total linear momentum should start at zero");
}

void testKeplerPeriods() {
    viazel::SolarSystem system;
    const auto& bodies = system.bodies();
    const double mercuryPeriod = system.orbitalPeriodYears(bodies[1]);
    const double earthPeriod = system.orbitalPeriodYears(bodies[3]);
    const double jupiterPeriod = system.orbitalPeriodYears(bodies[5]);

    expect(std::abs(mercuryPeriod - 0.2408) < 0.002, "Mercury period should match ~0.2408 yr");
    expect(std::abs(earthPeriod - 1.0) < 1e-4, "Earth period should match ~1.000 yr");
    expect(std::abs(jupiterPeriod - 11.86) < 0.05, "Jupiter period should match ~11.86 yr");
}

void testEnergyAndMomentumConservation() {
    viazel::SolarSystem system;
    system.daysPerSecond = 365.256363004F;
    const double initialEnergy = system.totalEnergy();
    const double initialAngularMomentum = system.angularMomentum();

    for (int step = 0; step < 250; ++step) {
        system.update(0.02);
    }

    const double finalEnergy = system.totalEnergy();
    const double relativeEnergyDrift = std::abs(finalEnergy - initialEnergy) / std::abs(initialEnergy);
    const double finalAngularMomentum = system.angularMomentum();
    const double relativeAngularDrift =
        std::abs(finalAngularMomentum - initialAngularMomentum) / std::abs(initialAngularMomentum);

    glm::dvec2 momentum(0.0);
    for (const viazel::Body& body : system.bodies()) {
        momentum += body.velocity * body.mass;
    }

    expect(std::abs(system.simulationYears() - 5.0) < 1e-6, "Simulation should advance 5 years");
    expect(relativeEnergyDrift < 1e-5, "Verlet relative energy drift should stay below 1e-5");
    expect(relativeAngularDrift < 1e-5, "Angular momentum drift should stay below 1e-5");
    expect(glm::length(momentum) < 1e-10, "Linear momentum should remain conserved");
}

void testResetRestoresInitialState() {
    viazel::SolarSystem system;
    const glm::dvec2 initialEarthPos = system.bodies()[3].position;
    system.daysPerSecond = 500.0F;
    for (int i = 0; i < 30; ++i) {
        system.update(0.02);
    }
    expect(system.simulationYears() > 0.0, "Simulation years should advance before reset");
    expect(system.bodies()[3].trail.size() > 1, "Earth trail should accumulate points");

    system.reset();
    expect(system.simulationYears() == 0.0, "Reset should zero simulationYears");
    expect(glm::length(system.bodies()[3].position - initialEarthPos) < 1e-12,
           "Reset should restore initial Earth position");
    expect(system.bodies()[3].trail.size() == 1, "Reset should re-seed trails with 1 point");
}

void testCameraStateDefaultsAndRecenter() {
    viazel::SolarSystem system;
    expect(system.camera.scaleMode == viazel::ScaleMode::Logarithmic,
           "Default scale mode should be Logarithmic");
    system.camera.panOffset = glm::dvec2(0.4, -0.25);
    system.camera.followSelected = true;
    system.camera.recenter();
    expect(glm::length(system.camera.panOffset) < 1e-12, "Recenter should zero panOffset");
    expect(!system.camera.followSelected, "Recenter should disable followSelected");
}

void testPresetsAndGravityMultiplier() {
    viazel::SolarSystem system;
    const glm::dvec2 baseEarthAccel = system.acceleration(3);
    system.gravityMultiplier = 2.0;
    const glm::dvec2 doubledEarthAccel = system.acceleration(3);
    expect(glm::length(doubledEarthAccel - baseEarthAccel * 2.0) < 1e-9,
           "Doubling gravityMultiplier should double gravitational acceleration");

    system.setPreset(viazel::SimulationPreset::InnerSolarSystem);
    expect(system.bodies().size() == 5, "InnerSolarSystem preset should have 5 bodies");

    system.setPreset(viazel::SimulationPreset::BinaryStar);
    expect(system.bodies().size() == 4, "BinaryStar preset should have 4 bodies");
    const double initialEnergy = system.totalEnergy();
    system.daysPerSecond = 180.0F;
    for (int i = 0; i < 100; ++i) {
        system.update(0.02);
    }
    const double drift = std::abs(system.totalEnergy() - initialEnergy) / std::abs(initialEnergy);
    expect(drift < 1e-4, "BinaryStar preset should conserve energy");

    system.setPreset(viazel::SimulationPreset::CometEncounter);
    expect(system.bodies().size() == 7, "CometEncounter preset should have 7 bodies");
}

void testAddRemoveAndCollisionMerge() {
    viazel::SolarSystem system;
    system.setPreset(viazel::SimulationPreset::InnerSolarSystem);
    const std::size_t initialCount = system.bodies().size();

    viazel::Body asteroid1{"Asteroide-1", "Planete", 2.0e-5, 2.0, 0.0, 0.0, 0.0,
                           glm::dvec2(2.0, 0.0), glm::dvec2(0.0, 4.0),
                           viazel::Color{200, 200, 200, 255}, 5.0F, {}};
    viazel::Body asteroid2{"Asteroide-2", "Planete", 1.0e-5, 2.0, 0.0, 0.0, 0.0,
                           glm::dvec2(2.005, 0.0), glm::dvec2(0.0, 1.0),
                           viazel::Color{200, 200, 200, 255}, 5.0F, {}};

    const std::size_t idx1 = system.addBody(asteroid1);
    const std::size_t idx2 = system.addBody(asteroid2);
    expect(system.bodies().size() == initialCount + 2, "addBody should append two bodies");
    expect(idx2 == idx1 + 1, "Added body indices should increment");

    system.enableCollisions = true;
    system.daysPerSecond = 1.0F;
    system.update(0.001);
    expect(system.bodies().size() == initialCount + 1,
           "Colliding bodies should merge when enableCollisions is true");

    const viazel::Body& merged = system.bodies().back();
    expect(std::abs(merged.mass - 3.0e-5) < 1e-12, "Merged body should conserve total mass");
    expect(std::abs(merged.velocity.y - 3.0) < 0.05,
           "Merged body should approximately conserve y momentum");

    expect(system.removeBody(system.bodies().size() - 1), "removeBody should remove last body");
    expect(system.bodies().size() == initialCount, "Count should return to initialCount");
}

void testTimeReversibilityAndOsculatingElements() {
    viazel::SolarSystem system;
    const double oscA = system.osculatingSemiMajorAxisAu(3);
    const double oscE = system.osculatingEccentricity(3);
    expect(std::abs(oscA - 1.0) < 0.01, "Earth osculating semi-major axis should be ~1.0 AU");
    expect(std::abs(oscE - 0.0167) < 0.005, "Earth osculating eccentricity should be ~0.0167");

    const glm::dvec2 startEarth = system.bodies()[3].position;
    system.daysPerSecond = 365.256363004F;
    for (int i = 0; i < 40; ++i) {
        system.update(0.02);
    }
    expect(system.telemetry().distanceAu.size() > 5,
           "Telemetry history should accumulate samples during simulation");

    system.reverseTime = true;
    for (int i = 0; i < 40; ++i) {
        system.update(0.02);
    }
    const double returnError = glm::length(system.bodies()[3].position - startEarth);
    expect(returnError < 1e-6, "Verlet integration should be time-reversible");

    system.paused = true;
    system.reverseTime = false;
    const double yearsBeforeStep = system.simulationYears();
    system.stepDays(1.0);
    expect(system.simulationYears() > yearsBeforeStep,
           "stepDays should advance simulation even when paused");
}

} // namespace

int main() {
    testInitialBarycenterAndMomentum();
    testKeplerPeriods();
    testEnergyAndMomentumConservation();
    testResetRestoresInitialState();
    testCameraStateDefaultsAndRecenter();
    testPresetsAndGravityMultiplier();
    testAddRemoveAndCollisionMerge();
    testTimeReversibilityAndOsculatingElements();

    if (failures == 0) {
        std::cout << "All SolarSystemTests passed.\n";
        return 0;
    }
    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
