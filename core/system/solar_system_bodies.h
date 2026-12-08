#pragma once

#include "constants/solar_system_constants.h"
#include "particle.h"

/**
 * @file
 * @brief Reusable Sun, Earth, and Moon records for the initial-condition presets.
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

    /// Initial conditions for Earth.
    inline const ParticleInitialConditions Earth =
    {
        "Earth",
        EARTH_MASS,
        EARTH_RADIUS,
        EARTH_POSITION,
        EARTH_VELOCITY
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
