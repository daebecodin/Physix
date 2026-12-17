#include "demo/presets/debris/debris_presets.h"
#include "system/particle_body.h"

#include <cmath>

namespace Physix::Debris
{
    System<double> build_tidal_disruption()
    {
        System<double>::Builder builder(1.0, 0.0);
        builder.gravity_softening(gravity_softening);
        builder.add({"Primary", 1.0, 1.0});

        constexpr double apoapsis = 8.0;
        constexpr double periapsis = 1.8;
        constexpr double semi_major_axis = (apoapsis + periapsis) / 2.0;
        constexpr double debris_mass = 0.012;
        constexpr double debris_radius = 0.43;

        const double speed = std::sqrt(
                2.0 / apoapsis - 1.0 / semi_major_axis
                );

        const auto debris = make_particle_body(
                {apoapsis, 0.0, 0.0}, 
                {0.0, speed, 0.0}, 
                debris_mass,
                debris_radius
            );

        for (const auto& particle : debris)
        {
            builder.add_debris(particle);
        }

        auto system = builder.build();

        return system;

    }
}
