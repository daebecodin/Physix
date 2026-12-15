#pragma once

#include "plot/position_plot.h"
#include "system/simulation.h"
#include <span>
#include <string_view>

namespace Physix::Plot
{
    /**
     * @brief Draws the trajectory and relative energy error for each run.
     * @details Matplot++ waits for Enter. ImPlot3D displays the runs in one interactive window.
     * @param names One trajectory window name per run, in the same order as runs.
     * @param runs One recorded history per integrator.
     * @param options Appearance of the trajectory plots.
     */
    void plot(std::span<const std::string_view> names, std::span<const PositionHistory> runs, const Options& options);
}
