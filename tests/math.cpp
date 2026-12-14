/**
 * @file
 * @brief Regression checks for gravity, orbital, and projectile calculations.
 */

#include "math/gravity.h"
#include "math/orbital.h"
#include "math/projectile.h"
#include "constants.h"
#include "math/ode.h"
#include "particle.h"

#include <array>
#include <cassert>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

/**
 * @brief Checks numerical results across the batch and packed-state solvers.
 * @return Zero when the regression checks complete successfully.
 */
int main()
{
    constexpr double G = 4 * std::numbers::pi * std::numbers::pi;
    constexpr double solarMass = 1.0;
    constexpr double planetMass = 1e-3;

    ParticleBatch batch{"Sun and planet"};
    batch.add({"Sun", solarMass, 0, {0, 0, 0}, {0, 0, 0}});
    batch.add({"Planet", planetMass, 0, {1, 0, 0}, {0, 2 * std::numbers::pi, 0}});

    std::vector<double> acceleration;
    math::computeAccel(batch, G, acceleration);
    assert(acceleration.size() == 6);
    assert(std::abs(acceleration[0] - G * planetMass) < 1e-12);
    assert(std::abs(acceleration[3] + G) < 1e-12);
    assert(acceleration[4] == 0 && acceleration[5] == 0);

    const std::array<double, 12> state{0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2 * std::numbers::pi, 0};
    const std::array<double, 2> masses{solarMass, planetMass};
    std::array<double, 12> derivatives{};
    math::ode_n_body_first_order<double>(state, masses.size(), G, masses, derivatives);
    for (std::size_t i = 0; i < acceleration.size(); ++i)
    {
        assert(derivatives[i] == state[6 + i]);
        assert(derivatives[6 + i] == acceleration[i]);
    }

    constexpr double softening = 0.5;
    math::computeAccel(batch, G, acceleration, softening);
    math::ode_n_body_first_order<double>(state, masses.size(), G, masses, derivatives, softening);
    assert(derivatives[9] == acceleration[3]);
    assert(std::abs(acceleration[3] + G / std::pow(1 + softening * softening, 1.5)) < 1e-12);

    constexpr double siG = Physix::GravitationalForces::UNIVERSAL_GRAVITY;
    const std::vector<Body> bodies{{"Sun", solarMass, {0, 0, 0}, {}},
                                  {"Planet", planetMass, {1, 0, 0}, {}}};
    const auto orbitalAcceleration = math::systemAccelerations(bodies);
    const auto pairAcceleration = math::gravitationlAcceleration(bodies[0], bodies[1]);
    math::computeAccel(batch, siG, acceleration);
    assert(orbitalAcceleration[1].data() == pairAcceleration.data());
    assert(orbitalAcceleration[1].getX() == acceleration[3]);
    assert(math::distanceFromSun(bodies, 1) == 1.0);
    assert(math::circularOrbitSpeed(solarMass, 1.0) == std::sqrt(siG));

    // The packed solver supports float and skips massless sources even at zero separation.
    const std::array<float, 12> overlapping{};
    const std::array<float, 2> massless{};
    std::array<float, 12> floatDerivatives{};
    math::ode_n_body_first_order<float>(overlapping, massless.size(), 1.0f,
                                      massless, floatDerivatives);
    assert(floatDerivatives == overlapping);

    bool rejectedOverlap = false;
    try
    {
        math::systemAccelerations({Body{}, Body{}});
    }
    catch (const std::invalid_argument&)
    {
        rejectedOverlap = true;
    }
    assert(rejectedOverlap);

    assert((math::solveQuadratic(1, -3, 2) == std::vector<double>{2, 1}));
    assert(math::timeOfFlight(9.8, 0, 0) == 2.0);
    assert(math::velocityMagnitude(3, 4) == 5.0);
}
