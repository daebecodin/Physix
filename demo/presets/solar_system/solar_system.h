/*
 * 
 */
#pragma once
#include "demo/presets/catalog.h"
#include "system.h"
#include <string_view>

namespace Physix::SolarSystem 
{
    System<double> build_solar_system();
    inline constexpr std::string_view name = "Milky Way Galaxy";
    /*
     * The timestep is measured in days. Leapfrog at 0.04 days differed from
     * RK4 at 0.02 days by about 0.000027 AU for Mercury after 360 days,
     * providing good accuracy for the interactive Solar System preset.
     */
    inline constexpr double timestep = 0.04;
    inline constexpr double speed = 8.0;
}

namespace Physix::Presets
{
    inline constexpr Demo::PresetInfo SolarSystem 
    {
        .id = Preset::SolarSystem,
            .name = SolarSystem::name,
            .timestep = SolarSystem::timestep,
            .speed = SolarSystem::speed,
            .method = 1,
            .build = [](Demo::PresetOptions)
            {
                return SolarSystem::build_solar_system();
            }
    };
}


