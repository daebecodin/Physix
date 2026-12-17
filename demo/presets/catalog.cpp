#include "demo/presets/catalog.h"
#include "demo/presets/asteroid_belt/asteroid_belt.h"
#include "demo/presets/debris/debris_presets.h"
#include "demo/presets/tracer_disk/tracer_disk.h"
#include "demo/presets/solar_system/solar_system.h"
#include "demo/presets/binary/binary_preset.h"
#include "demo/presets/solitary/solitary_preset.h"

#include <array>
#include <limits>

namespace Physix::Demo
{
    namespace
    {
        constexpr std::array catalog {
            PresetInfo{Presets::Solitary},
            PresetInfo{Presets::Binary},
            PresetInfo{Presets::SolarSystem},
            PresetInfo{Presets::TidalDisruption},
            PresetInfo{Presets::TracerDisk},
            PresetInfo{Presets::AsteroidBelt}
        };

        consteval bool valid_builtin_catalog(std::span<const PresetInfo> presets)
        {
            const auto finite_nonnegative = [](double value) {
                return value >= 0.0 && value <= std::numeric_limits<double>::max();
            };
            for (std::size_t i = 0; i < presets.size(); ++i)
            {
                const auto& preset = presets[i];
                if (preset.name.empty() || !preset.build ||
                    !finite_nonnegative(preset.timestep) || preset.timestep == 0.0 ||
                    !finite_nonnegative(preset.speed) ||
                    !finite_nonnegative(preset.launch_speed_scale) ||
                    !finite_nonnegative(preset.camera_fit_scale) || preset.camera_fit_scale == 0.0)
                {
                    return false;
                }
                for (const auto& previous : presets.first(i))
                {
                    if (preset.name == previous.name)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        static_assert(valid_builtin_catalog(catalog), "Invalid or duplicate built-in preset");
    }
    std::span<const PresetInfo> preset_catalog()
    {
        return catalog;
    }
}
