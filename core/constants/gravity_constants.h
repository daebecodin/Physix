#pragma once

/**
 * @file
 * @brief Gravity constants in SI units.
 */

namespace Physix::GravitationalForces {

    /// Universal gravitational constant in cubic meters per kilogram per second squared.
    inline constexpr double UNIVERSAL_GRAVITY = 6.67430e-11;

    /// Earth surface gravity used by the projectile model, in meters per second squared.
    constexpr double EARTH_GRAVITY = 9.8;
}
