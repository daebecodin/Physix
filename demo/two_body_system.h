#pragma once

#include "particle.h"
#include "system/system.h"

#include <cmath>

namespace Physix::Demo
{
    /*
     * The circular orbit has a period of about 10.88 model time units.
     * Leapfrog at 0.01 has a relative position error of about 0.0067% over
     * the demo's 12-unit duration and only needs 1200 integration steps.
     */
    inline constexpr double two_body_timestep = 0.01;

    /*
     * constructs and returns a 2 body system
     *
     * central star
     *
     * orbiting mass
     *
     *
     * cn make an overload to accepts arguments
     */
    inline System<double> make_two_body_system()
    {
        constexpr double gravity = 1.0;
        constexpr double star_mass = 9.0;
        constexpr double orbit_radius = 3.0;
        const double orbit_speed = std::sqrt(gravity * star_mass / orbit_radius);

        const ParticleInitialConditions star 
        {
            .name = "Star", .mass = star_mass, .radius = 0.2
        };

        const ParticleInitialConditions orbiter
        {
            .name = "Orbiter", 
                .mass = 0.0, 
                .radius = 0.08,
                .position = {orbit_radius, 0.0, 0.0}, 
                .velocity = {0.0, orbit_speed, 0.0
        }};

        return {
            System<double>::Builder(gravity, 0.0)
            .add(star)
            .add(orbiter)
            .build()
        };
    }
}
