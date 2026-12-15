#pragma once
/*
 * 
 */

#include "trajectory.h"

namespace Physix::Plot 
{

    /*
     * traces the path of an orbit
     *
     * @param snapshots Vector of position data at various instances
     */
    inline std::vector<Trajectory> make_paths(const std::vector<PositionSnapshot>& snapshots)
    {
        // return on empty
        if (snapshots.empty())
        {
            return {};
        }

        // path per body
        std::vector<Trajectory> paths(snapshots[0].x.size());

        // each snapshot
        for (const auto& [snap_x, snap_y, snap_z]: snapshots)
        {
            // each particle; append another point per snapshot
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                auto& [path_x, path_y, path_z] = paths[i];
                path_x.push_back(snap_x[i]);
                path_y.push_back(snap_y[i]);
                path_z.push_back(snap_z[i]);
            }
        }
        return paths;
    }
}



