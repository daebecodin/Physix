/*
 * 
 */
#include "integrators/leapfrog.h"
#include "simulation.h"
#include "system.h"
#include "integrators/euler.h"
#include "system.h"
#include "plot/trajectory.h"
#include "plot/paths.h"

int main() 
{
    const Preset preset = Preset::SolarSystem;
    auto system = System<double>::build_preset(preset);

    const EulerIntegrator euler;
    const LeapfrogIntegrator leapfrog;

    int y1 {3650};
    int y200 {730'500};

    const auto plot1 = record_position(system, euler, 0.1, y200, 10);
    const auto plot2 = record_position(system, leapfrog, 0.1, y200, 10);

    const auto path1 = Physix::Plot::make_paths(plot1.snapshots);
    const auto path2 = Physix::Plot::make_paths(plot2.snapshots);

    std::vector<std::vector<Physix::Plot::Trajectory>> paths {path1, path2};

    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";

    Physix::Plot::trajectories(paths, options);
    return 0;

}
