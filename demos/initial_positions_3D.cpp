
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

    // system settings
    const std::size_t y200 = 730'500;
    const size_t save_every = 10;

    // position history
    const RecordParams sys_euler 
    {
        .name = euler.name(),
            .system = system, 
            .integrator = euler, 
            .dt = 0.1, 
            .steps = y200, 
            .save_every = save_every

    };
    const auto plot1 = record_position(sys_euler);

    const RecordParams sys_leapfrog 
    {
        .name = leap_frog.name(),
            .system = system, 
            .integrator = leap_frog, 
            .dt = 0.1, 
            . steps = y200, 
            .save_every = save_every
    };
    const auto plot2 = record_position(sys_leapfrog);

    const RecordParams sys_rk4
    {
        .name = rk4.name(),
            .system = system, 
            .integrator = rk4, 
            .dt = 0.1, 
            .steps = y200,  
            .save_every = save_every
    };
    const auto plot3 = record_position(sys_rk4);

    // paths for current particle count
    const auto path1 = Physix::Plot::make_paths(plot1.snapshots);
    const auto path2 = Physix::Plot::make_paths(plot2.snapshots);
    const auto path3 = Physix::Plot::make_paths(plot3.snapshots);

    // plot data
    const std::vector<std::vector<Physix::Plot::Trajectory>> plots {path1, path2, path3};
    const std::vector<std::string_view> names {sys_euler.name, sys_leapfrog.name, sys_rk4.name};

    // plotting options
    Physix::Plot::Options options;
    options.dimension = Physix::Plot::Dimension::ThreeD;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.z_label = "z (AU)";
    options.camera_offset  = std::array{2.0f, -3.0f, 7.0f};

    // Plot
    Physix::Plot::trajectories(names, plots, options);


    return 0;

}
