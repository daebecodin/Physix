#pragma once

#include "demo/presets/catalog.h"
#include "demo/presets/preset.h"
#include "system/system.h"

namespace Physix::Debris
{
    /*
     * A 0.01 model timestep resolves close encounters and debris contacts
     * twice as often as 0.02. Absorption and clump statistics remain
     * sensitive to the timestep and integrator, so quantitative studies
     * should check convergence at finer steps.
     */
    inline constexpr double timestep = 0.01;

    System<double> build_tidal_disruption();
}

namespace Physix::Presets
{
    inline constexpr Demo::PresetInfo TidalDisruption
    {
            .id = Preset::TidalDisruption,
                .name = "Tidaal Disruption",
                .timestep = Debris::timestep,
                .speed = 8.0,
                .method = 1,
                .build = [](Demo::PresetOptions)
                {
                    return Debris::build_tidal_disruption();
                }
    };
}
