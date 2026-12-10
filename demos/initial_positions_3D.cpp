
/*
 * 
 */
#include "plot/position_plot.h"
#include "system/system.h"
#include "plot/trajectory.h"
#include "integrators/euler.h"
#include "system/simulation.h"

int main() 
{
    /*
     * 
     */
    const Preset preset = Preset::SunEarth;
    auto system = System<double>::build_preset(preset);

    // chosen integrator
    const EulerIntegrator euler;

    /*
     * setup integration through position snapshots
     */
    // position history
    const auto history = record_position(system, euler, 0.1, 3650, 10);
    // paths for current particle count
    const auto paths = Physix::Plot::make_paths(history.snapshots);

    Physix::Plot::Options options;
    options.dimension = Physix::Plot::Dimension::ThreeD;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.z_label = "z (AU)";
    Physix::Plot::trajectory(paths, options);

    return 0;

}
