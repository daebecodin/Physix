#pragma once

#include "constants/solar_system_constants.h"
#include "particle.h"
#include <array>

/**
 * @file
 * @brief Reusable Sun, planet, and Moon records for the initial-condition presets.
 * @see solar_system_constants.h
 */

namespace Physix::InitialConditions {

    /// Initial conditions for the Sun.
    inline const ParticleInitialConditions Sun =
    {
        "Sun",
        SUN_MASS,
        SUN_RADIUS,
        SUN_POSITION,
        SUN_VELOCITY
    };

    inline const ParticleInitialConditions Mercury =
    {
        "Mercury", MERCURY_MASS, MERCURY_RADIUS, MERCURY_POSITION, MERCURY_VELOCITY
    };

    inline const ParticleInitialConditions Venus =
    {
        "Venus", VENUS_MASS, VENUS_RADIUS, VENUS_POSITION, VENUS_VELOCITY
    };

    /// Initial conditions for Earth.
    inline const ParticleInitialConditions Earth =
    {
        "Earth",
        EARTH_MASS,
        EARTH_RADIUS,
        EARTH_POSITION,
        EARTH_VELOCITY
    };

    inline const ParticleInitialConditions Mars =
    {
        "Mars", MARS_MASS, MARS_RADIUS, MARS_POSITION, MARS_VELOCITY
    };

    inline const ParticleInitialConditions Jupiter =
    {
        "Jupiter", JUPITER_MASS, JUPITER_RADIUS, JUPITER_POSITION, JUPITER_VELOCITY
    };

    inline const ParticleInitialConditions Saturn =
    {
        "Saturn", SATURN_MASS, SATURN_RADIUS, SATURN_POSITION, SATURN_VELOCITY
    };

    inline const ParticleInitialConditions Uranus =
    {
        "Uranus", URANUS_MASS, URANUS_RADIUS, URANUS_POSITION, URANUS_VELOCITY
    };

    inline const ParticleInitialConditions Neptune =
    {
        "Neptune", NEPTUNE_MASS, NEPTUNE_RADIUS, NEPTUNE_POSITION, NEPTUNE_VELOCITY
    };

    inline const std::array SolarSystem {
        Sun, Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune
    };

    /// Initial conditions for the Moon.
    inline const ParticleInitialConditions Moon =
    {
        "Moon",
        MOON_MASS,
        MOON_RADIUS,
        MOON_POSITION,
        MOON_VELOCITY
    };
}
