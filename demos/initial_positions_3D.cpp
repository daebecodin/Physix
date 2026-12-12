
/*
 * 
 */
#include "integrators/leapfrog.h"
#include "plot/position_plot.h"
#include "system/system.h"
#include "plot/trajectory.h"
#include "integrators/euler.h"
#include "system/simulation.h"
#include "plot/paths.h"

int main() 
{
    /*
     * 
     */
    const Preset preset = Preset::SunEarth;
    auto system = System<double>::build_preset(preset);

    // chosen integrator
    const EulerIntegrator euler;
    const LeapfrogIntegrator leap_frog;

    // position history
    const auto plot1 = record_position(system, euler, 0.1, 3650, 10);
    const auto plot2 = record_position(system, leap_frog, 0.1, 3650, 10);
    // paths for current particle count
    const auto paths1 = Physix::Plot::make_paths(plot1.snapshots);
    const auto paths2 = Physix::Plot::make_paths(plot2.snapshots);

    // plotting options
    Physix::Plot::Options options;
    options.dimension = Physix::Plot::Dimension::ThreeD;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.z_label = "z (AU)";

    // plot trajectory
    Physix::Plot::trajectory(paths1, options);
    Physix::Plot::trajectory(paths2, options, false);

    return 0;

}
