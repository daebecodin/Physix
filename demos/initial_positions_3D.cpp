
/*
 * 
 */
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "plot/position_plot.h"
#include "system/system.h"
#include "plot/trajectory.h"
#include "integrators/euler.h"
#include "system/simulation.h"
#include "plot/paths.h"
#include <string_view>
#include <vector>

int main() 
{
    /*
     * 
     */
    const Preset preset = Preset::SolarSystem;
    auto system = System<double>::build_preset(preset);

    // chosen integrator
    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leap_frog;
    const math::RK4Integrator rk4;

    //steps
    const double y200 = 730'500;
    const double y1 = 3650;

    // position history
    const auto plot1 = record_position(system, euler, 0.1, y200, 10);
    const auto plot2 = record_position(system, leap_frog, 0.1, y200, 10);
    const auto plot3 = record_position(system, rk4, 0.1, y200, 10);
    // paths for current particle count
    const auto path1 = Physix::Plot::make_paths(plot1.snapshots);
    const auto path2 = Physix::Plot::make_paths(plot2.snapshots);
    const auto path3 = Physix::Plot::make_paths(plot3.snapshots);

    // plotting options
    Physix::Plot::Options options;
    options.dimension = Physix::Plot::Dimension::ThreeD;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.z_label = "z (AU)";
    options.camera_offset  = std::array{2.0f, -3.0f, 7.0f};

    // plot trajectory
    const std::vector<std::vector<Physix::Plot::Trajectory>> plots {path1, path2, path3};
    const std::vector<std::string_view> names {"Forward Euler", "Leapfrog", "RK4"};

    Physix::Plot::trajectories(names, plots, options);


    return 0;

}
