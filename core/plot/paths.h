/*
 * 
 */

#include "system.h"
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



