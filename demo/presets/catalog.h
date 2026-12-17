#pragma once

#include "demo/presets/preset.h"
#include <span>
#include <string_view>

namespace Physix::Demo
{
    enum class UnitSystem { Model, SolarDays, SolarYears };

    /*
     * 
     */
    struct PresetInfo
    {
        const std::string_view name;
        double timestep = 0.4;
        double speed = 24.0;
        std::optional<std::size_t> method {};
        bool tracer_disk {};
        System<double> (*build)(PresetOptions) = nullptr;
        UnitSystem units = UnitSystem::Model;
        double launch_speed_scale = 0.01;
        double camera_fit_scale = 1.0;
    };

    std::span<const PresetInfo> preset_catalog();
}
