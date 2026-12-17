/*
 * 
 */

#pragma once

#include "core/system/system.h"
#include "demo/presets/catalog.h"
#include "demo/presets/preset.h"


namespace Physix::AsteroidBelt
{
    System<double> build_asteroid_belt(Demo::PresetOptions options);

    /*
     * At 1/120 year, the innermost asteroid orbit has about 339 integration
     * steps. Leapfrog gives a maximum relative position error of about
     * 0.49% over the 20-year animation. Halving the timestep reduces that
     * error to about 0.12%.
     */
    inline constexpr double timestep = 1.0 / 120;
    inline constexpr double speed = 8.0;
}

namespace Physix::Presets
{
    inline constexpr Demo::PresetInfo AsteroidBelt
    {
        .id = Preset::AsteroidBelt,
            .name = "Asteroid Belt",
            .timestep = AsteroidBelt::timestep,
            .speed = AsteroidBelt::speed,
            .method = 1,
            .build = [](Demo::PresetOptions options)
            {
                return AsteroidBelt::build_asteroid_belt(options);
            },
            .units = Demo::UnitSystem::SolarYears,
    };
}
