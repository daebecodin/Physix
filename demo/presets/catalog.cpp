#include "demo/presets/catalog.h"
#include "demo/presets/asteroid_belt/asteroid_belt.h"
#include "demo/presets/debris/debris_presets.h"
#include "demo/presets/tracer_disk/tracer_disk.h"
#include "demo/presets/solar_system/solar_system.h"
#include "demo/presets/binary/binary_preset.h"
#include "demo/presets/solitary/solitary_preset.h"

#include <array>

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
    }
    std::span<const PresetInfo> preset_catalog()
    {
        return catalog;
    }
}
