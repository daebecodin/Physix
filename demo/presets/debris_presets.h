#pragma once

#include "system/system.h"
#include "system/particle_body.h"

namespace Physix::Debris
{
    inline constexpr double timestep = 0.02;

    System<double> build_moon_disk();
    System<double> build_tidal_disruption();
}
