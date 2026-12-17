#pragma once

#include "constants/solar_system_constants.h"
#include "particle.h"
#include <array>
#include <cmath>

/**
 * @file
 * @brief Fixed body records for the initial-condition presets.
 * @see solar_system_constants.h
 */

namespace Physix::InitialConditions {

    /*
     * starting both bodies with equal / opposite speed and position
     */
    inline const auto Binary = [] 
    {
        // initial speed
        const double speed = std::sqrt(600.0 / 480.0);

        ParticleInitialConditions primary {"Primary", 600, 15, {-120, 0, 0}, {0, -speed, 0}};
        ParticleInitialConditions secondary {"Secondary", 600, 15, {120, 0, 0}, {0, speed, 0}};


        return std::array {primary, secondary};
    }();

    
    /*
     *  Solitary system
     *  Objects starting with 0 movement at the systems origin
     */
    inline const auto Solitary = [] 
    {
       ParticleInitialConditions body {"body", 600, 15, {0, 0, 0}, {0, 0, 0}};

        return body;
    }();
    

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

    /// Initial conditions for the Moon.
    inline const ParticleInitialConditions Moon =
    {
        "Moon",
        MOON_MASS,
        MOON_RADIUS,
        MOON_POSITION,
        MOON_VELOCITY
    };

 inline const std::array SolarSystem 
    {
        Sun, Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune
    };
}
