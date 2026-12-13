#include "plot/plot_runs.h"
#include "plot/energy.h"
#include "plot/paths.h"
#include "plot/trajectory.h"
#include <iostream>

namespace Physix::Plot
{
    void plot_runs(std::span<const PositionHistory> runs, const Options& options)
    {
        for (const auto& run : runs)
        {
            // Use the same run's snapshots and energy samples for both figures.
            const auto paths = make_paths(run.snapshots);
            trajectory(paths, options, false);
            relative_energy_error(run.times, run.energies, false);
        }

        // Keep the figures open until Enter is pressed.
        std::cin.get();
    }
}
