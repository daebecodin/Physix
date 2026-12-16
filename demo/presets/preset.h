#pragma once

#include "particle/particle.h"

#include <cstddef>
#include <optional>
#include <span>

template <class Real>
class System;

enum class Preset
{
    SolarSystem, SunEarth, EarthMoon, Empty, Binary, MoonDisk, TracerDisk, TidalDisruption, AsteroidBelt
};

namespace Physix::Demo
{
    inline constexpr std::size_t default_disk_tracers = 4096;

    struct PresetOptions
    {
        std::optional<std::size_t> tracer_count {};
    };

    /** @brief Constructs a fresh system using the named preset and any count override. */
    System<double> build_preset(Preset id, PresetOptions options = {});

    /** @brief Solar body records shared with the templated System factory. */
    std::span<const ParticleInitialConditions> solar_bodies(Preset id);
}
