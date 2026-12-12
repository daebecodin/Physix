/*
 * 
 */
#include "simulation.h"
#include "system.h"
#include "integrators/euler.h"
#include "system.h"
#include "plot/trajectory.h"
#include "plot/paths.h"

int main() 
{
    const Preset preset = Preset::SunEarth;
    auto system = System<double>::build_preset(preset);

    const EulerIntegrator euler;

    int steps {3650};

    const auto history = record_position(system, euler, 0.1, steps, 10);


    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";

    const auto paths = Physix::Plot::make_paths(history.snapshots);
    Physix::Plot::trajectory(paths, options);
    return 0;

}
