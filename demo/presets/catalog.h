#pragma once

#include "demo/presets/preset.h"
#include "system/system.h"
#include <string_view>

namespace Physix::Demo
{
    enum class UnitSystem { Model, SolarDays, SolarYears };

    struct PresetInfo
    {
        Preset id;
        const char* name;
        double timestep = 0.4;
        double speed = 24.0;
        std::optional<std::size_t> method {};
        bool smooth_debris {};
        bool tracer_disk {};
        UnitSystem units = UnitSystem::Model;
    };

    std::span<const PresetInfo> preset_catalog();
    const PresetInfo& preset_info(Preset id);
    const PresetInfo* find_preset(std::string_view name);
}
