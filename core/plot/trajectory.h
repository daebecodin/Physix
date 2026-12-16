#pragma once

/**
 * @file
 * @brief Builds and renders particle trajectories.
 */

#include "plot/position_plot.h"
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Plot {
/** @brief Coordinate samples for one body, in time order. */
struct Trajectory {
  std::vector<double> x;
  std::vector<double> y;
  std::vector<double> z;
};

/**
 * @brief Draws each body's trajectory and marks its final position.
 * @details All bodies share one figure. A 2D plot shows their paths in the XY
 * plane.
 * @param name Title of the trajectory figure.
 * @param paths One coordinate history per body, with samples in time order.
 * @param options Plot dimension, axis labels, title, and 3D view settings.
 * @param wait Matplot++ can return immediately. Use a grouped plot overload for multiple ImPlot3D views.
 * @throws std::invalid_argument If the coordinate arrays used by the plot have
 * different lengths.
 */
void trajectory(const std::string_view name,
                const std::vector<Trajectory> &paths,
                const Options &options = {}, bool wait = true);

/** @brief Displays one group of trajectories using the selected backend. */
void plot(std::string_view name, const std::vector<Trajectory>& paths, const Options& options = {});

/*
 * @brief When closing one graph to open the next, main closes as soon as the
 * 2nd opens Likely due to the output steam closing at the end of the block
 * @param path_sets Vector of individual path buffers
 * @param options Plotting options
 */
void plot(std::span<const std::string_view> names,
        std::span<const std::vector<Trajectory>> path_sets,
                  const Options &options = {});

} // namespace Physix::Plot
