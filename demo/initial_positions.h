#pragma once

#include "demo/presets/solar_system/solar_system.h"
#include "plot/plot_runs.h"
#include "plot/position_plot.h"
#include "system/simulation.h"

#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Demo
{
    namespace plot = Physix::Plot;

    inline int run_initial_positions(plot::Dimension dimension, std::size_t save_every, std::span<const math::Integrator* const> integrators, std::optional<std::array<float, 3>> camera_offset = {})
    {

        const auto system = Presets::SolarSystem.build({});

        std::vector<std::string_view> names;
        names.reserve(integrators.size());

        std::vector<PositionHistory> runs;
        runs.reserve(integrators.size());

        /*
         * Compare each fixed-step integrator at 0.1 days over 200 years.
         * This keeps the integration and sample counts equal. RK4 has a
         * small long-term position error at this step. Leapfrog accumulates
         * phase error, and Euler's orbital drift illustrates its limitations.
         */
        constexpr double timestep = 0.1;
        constexpr std::size_t steps = 730'500;

        for (const auto* integrator : integrators)
        {
            names.push_back(integrator->name());

            const RecordParams params
            {
                .name = names.back(),
                .system = system,
                .integrator = *integrator,
                .dt = timestep,
                .steps = steps,
                .save_every = save_every
            };
            runs.push_back(record_position(params));
        }

        plot::Options options{
            .dimension = dimension,
            .x_label = "x (AU)",
            .y_label = "y (AU)",
            .z_label = "z (AU)",
            .show_legend = true,
            .camera_offset = camera_offset,
        };
        
        const auto& batch = system.particle_batch();
        const auto body_names =  batch.names();
        const auto masses = batch.masses();

        for (std::size_t i = 0; i < batch.batchSize(); ++i)
        {
            options.points.push_back({
                    .label = body_names[i],
                    .tooltip = std::format("Mass {:.6g} solar masses", masses[i])
                    });
        }

        plot::plot(names, runs, options);

        return 0;
    }
}
