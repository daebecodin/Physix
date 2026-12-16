#pragma once

#include "system/system.h"

namespace Physix::Debris
{
    inline constexpr double gravity_softening = 0.025;
    inline constexpr double timestep = 0.02;

    std::vector<ParticleInitialConditions> make_particle_body(const std::array<double, 3>& position,
                                                              const std::array<double, 3>& velocity,
                                                              double mass, double radius);
    System<double> build_moon_disk();
    System<double> build_tidal_disruption();
}
