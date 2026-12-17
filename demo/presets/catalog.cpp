#include "demo/presets/catalog.h"
#include "demo/presets/asteroid_belt/asteroid_belt.h"
#include "demo/presets/debris/debris_presets.h"
#include "demo/presets/body_presets.h"
#include "demo/presets/tracer_disk/tracer_disk.h"
#include "demo/presets/solar_system/solar_system.h"
#include "demo/presets/binary/binary_preset.h"
#include "demo/presets/solitary/solitary_preset.h"
#include "orbit/circular_belt.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace Physix::Demo
{
    namespace initial = Physix::InitialConditions;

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

    const PresetInfo& preset_info(Preset id)
    {
        const auto entry = std::ranges::find(catalog, id, &PresetInfo::id);
        if (entry == catalog.end())
        {
            throw std::invalid_argument("Unknown initial-condition preset.");
        }
        return *entry;
    }

    const PresetInfo* find_preset(std::string_view name)
    {
        const auto entry = std::ranges::find(catalog, name, &PresetInfo::name);
        return entry == catalog.end() ? nullptr : &*entry;
    }

    std::span<const ParticleInitialConditions> solar_bodies(Preset id)
    {
        if (id != Preset::SolarSystem)
        {
            throw std::invalid_argument("Expected the Solar System preset.");
        }
        return initial::SolarSystem;
    }

    System<double> build_preset(Preset id, PresetOptions options)
    {
        switch (id)
        {
            case Preset::Solitary:
                return Presets::Solitary.build(options);
            case Preset::Binary:
                return Presets::Binary.build(options);
            case Preset::SolarSystem:
                return Presets::SolarSystem.build(options);
            case Preset::TidalDisruption:
                return Presets::TidalDisruption.build(options);
            case Preset::TracerDisk:
                return Presets::TracerDisk.build(options);
            case Preset::AsteroidBelt:
                return Presets::AsteroidBelt.build(options);
        }
                throw std::invalid_argument("Unknown initial-condition preset.");
    }
}
