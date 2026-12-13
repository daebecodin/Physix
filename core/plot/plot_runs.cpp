#include "plot/plot_runs.h"
#include "plot/energy.h"
#include "plot/paths.h"
#include "plot/trajectory.h"
#include <iostream>
#include <span>
#include <stdexcept>
#include <string_view>

namespace Physix::Plot
{
    void plot_runs(std::span<const std::string_view> names, std::span<const PositionHistory> runs, const Options& options)
    {
        if (names.size() != runs.size())
        {
            throw std::invalid_argument("Each run needs one figure name.");
        }

        for (std::size_t i = 0; i < runs.size(); ++i)
        {
            // Use the same run's snapshots and energy samples for both figures.
            const auto paths = make_paths(runs[i].snapshots);
            trajectory(names[i], paths, options, false);
            relative_energy_error(runs[i].times, runs[i].energies, false);
        }

        // Keep the figures open until Enter is pressed.
        std::cin.get();
    }
}
