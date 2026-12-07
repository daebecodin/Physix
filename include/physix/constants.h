#pragma once

/**
 * @file
 * @brief Mass, distance, and gravity constants in SI units.
 */

/** @brief Reference masses of the Sun and planets in kilograms. */
namespace Physix::Masses{

    inline constexpr double SUN_MASS = 1.9884e30; // kg
    inline constexpr double MERCURY_MASS = 3.30e23;
    inline constexpr double VENUS_MASS   = 4.87e24;
    inline constexpr double EARTH_MASS   = 5.97e24;
    inline constexpr double MARS_MASS    = 6.42e23;
    inline constexpr double JUPITER_MASS = 1.898e27;
    inline constexpr double SATURN_MASS  = 5.68e26;
    inline constexpr double URANUS_MASS  = 8.68e25;
    inline constexpr double NEPTUNE_MASS = 1.02e26;
}

/** @brief Reference orbital distances from the Sun in meters. */
namespace Physix::Distances {

    inline constexpr double MERCURY_ORBITAL_DISTANCE = 5.79e10;
    inline constexpr double VENUS_ORBITAL_DISTANCE   = 1.082e11;
    inline constexpr double EARTH_ORBITAL_DISTANCE   = 1.496e11;
    inline constexpr double MARS_ORBITAL_DISTANCE    = 2.280e11;
    inline constexpr double JUPITER_ORBITAL_DISTANCE = 7.785e11;
    inline constexpr double SATURN_ORBITAL_DISTANCE  = 1.432e12;
    inline constexpr double URANUS_ORBITAL_DISTANCE  = 2.867e12;
    inline constexpr double NEPTUNE_ORBITAL_DISTANCE = 4.515e12;
}

/** @brief Constants used by the gravity calculations. */
namespace Physix::GravitationalForces {

    /// Universal gravitational constant in cubic meters per kilogram per second squared.
    inline constexpr double UNIVERSAL_GRAVITY = 6.67430e-11;
    /// Earth surface gravity used by the projectile model, in meters per second squared.
    constexpr double EARTH_GRAVITY = 9.8;
}



