#pragma once

#include "workspace_scene.h"

#include <array>
#include <optional>

namespace Physix::Render
{
    struct ScenePreset
    {
        const char* name;
        System<double> (*build)(std::size_t tracer_count);
        double timestep = 0.4;
        double speed = 24.0;
        std::optional<std::size_t> method {};
        bool smooth_debris {};
        bool tracer_disk {};

    };

    namespace presets
    {
        extern const ScenePreset empty;
        extern const ScenePreset binary;
        extern const ScenePreset moon_disk;
        extern const ScenePreset tracer_disk;
        extern const ScenePreset tidal_disruption;

        inline constexpr std::array menu {&empty, &binary, &moon_disk, &tracer_disk, &tidal_disruption};
    }
}
