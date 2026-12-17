/*
 * Preset for a solitary system
 */
#pragma once
#include "demo/presets/catalog.h"
#include "demo/presets/preset.h"
#include "system.h"


namespace Physix::Solitary
{
    System<double> build_solitary_system();
}

namespace Physix::Presets {
    inline constexpr Demo::PresetInfo Solitary
    {
            .name = "Solitary",
            /*
             * A single stationary body stays fixed at any valid timestep.
             * At 0.1, a circular tracer launched 30 units from the primary
             * had a relative position error below 0.05% over one orbit
             * with Leapfrog.
             */
            .timestep = 0.1,
            .speed = 8.0,
            .method = 1,
            .build = [](Demo::PresetOptions)
            {
               return Solitary::build_solitary_system();
            },
            /*
             * Leave room for an orbit around the radius-15 primary. With
             * a 1100-by-760 canvas, a radius-35 circular launch needs a
             * tangential drag of about 300 pixels at this launch scale.
             */
            .launch_speed_scale = 0.1,
            .camera_fit_scale = 0.35
    };
}




