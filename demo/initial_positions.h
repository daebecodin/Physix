#pragma once

#include "demo/presets/plot_options.h"
#include "plot/plot_runs.h"
#include "system/simulation.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Demo
{
    inline int run_initial_positions(int argc, char** argv, plot::Dimension dimension, std::size_t save_every,
                                     std::span<const math::Integrator* const> integrators,
                                     std::optional<std::array<float, 3>> camera_offset = {})
    {
        if (argc > 1)
        {
            return plot_preset_snapshot(argc, argv, dimension);
        }

        const auto& preset = preset_info(Preset::SolarSystem);
        const auto system = build_preset(preset.id);
        constexpr double timestep = 0.1;
        constexpr std::size_t steps = 730'500;

        std::vector<std::string_view> names;
        std::vector<PositionHistory> runs;
        names.reserve(integrators.size());
        runs.reserve(integrators.size());
        for (const auto* integrator : integrators)
        {
            names.push_back(integrator->name());
            runs.push_back(record_position({.name = names.back(), .system = system, .integrator = *integrator,
                                            .dt = timestep, .steps = steps, .save_every = save_every}));
        }

        auto options = preset_plot_options(preset, system, dimension);
        options.camera_offset = camera_offset;
        plot::plot(names, runs, options);
        return 0;
    }
}
