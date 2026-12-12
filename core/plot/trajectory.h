#pragma once

/**
 * @file
 * @brief Builds and renders particle trajectories.
 */

#include "plot/position_plot.h"
#include "system.h"

#include <vector>

namespace Physix::Plot
{
    /** @brief Coordinate samples for one body, in time order. */
    struct Trajectory
    {
        std::vector<double> x;
        std::vector<double> y;
        std::vector<double> z;
    };

    /**
     * @brief Draws each body's trajectory and marks its final position.
     * @details All bodies share one figure. A 2D plot shows their paths in the XY plane.
     * @param paths One coordinate history per body, with samples in time order.
     * @param options Plot dimension, axis labels, title, and 3D view settings.
     * @param wait Whether to wait for Enter after drawing the figure.
     * @throws std::invalid_argument If the coordinate arrays used by the plot have different lengths.
     */
    void trajectory(const std::vector<Trajectory>& paths, const Options& options = {}, bool wait = true);

    inline std::vector<Trajectory> make_paths(const std::vector<PositionSnapshot>& snapshots)
    {
        if (snapshots.empty())
        {
            return {};
        }

        // path per body
        std::vector<Trajectory> paths(snapshots[0].x.size());

        // each snapshot
        for (const auto& snapshot : snapshots)
        {
            // each particle; append another point per snapshot
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                paths[i].x.push_back(snapshot.x[i]);

                paths[i].y.push_back(snapshot.y[i]);

                paths[i].z.push_back(snapshot.z[i]);
            }
        }
        return paths;
    }


}
