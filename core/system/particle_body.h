#pragma once

#include "particle/particle.h"

namespace Physix::Debris
{
    inline constexpr double gravity_softening = 0.025;

    std::vector<ParticleInitialConditions> make_particle_body(const std::array<double, 3>& position,
                                                              const std::array<double, 3>& velocity,
                                                              double mass, double radius);
}
