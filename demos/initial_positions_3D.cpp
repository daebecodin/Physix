
/*
 * 
 */
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "plot/position_plot.h"
#include "plot/plot_runs.h"
#include "system/system.h"
#include "integrators/euler.h"
#include "system/simulation.h"
#include <array>
#include <format>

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

    const RecordParams sys_leapfrog 
    {
        .name = leap_frog.name(),
            .system = system, 
            .integrator = leap_frog, 
            .dt = 0.1, 
            . steps = y200, 
            .save_every = save_every
    };

    const RecordParams sys_rk4
    {
        .name = rk4.name(),
            .system = system, 
            .integrator = rk4, 
            .dt = 0.1, 
            .steps = y200,  
            .save_every = save_every
    };
    const std::array runs {record_position(sys_euler), record_position(sys_leapfrog), record_position(sys_rk4)};
    const std::array names {sys_euler.name, sys_leapfrog.name, sys_rk4.name};

    // plotting options
    Physix::Plot::Options options;
    options.dimension = Physix::Plot::Dimension::ThreeD;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.z_label = "z (AU)";
    options.camera_offset  = std::array{2.0f, -3.0f, 7.0f};
    options.show_legend = true;
    for (const auto& body : Physix::InitialConditions::SolarSystem)
        options.points.push_back({.label = body.name, .tooltip = std::format("Mass {:.6g} solar masses", body.mass)});

    // Plot
    Physix::Plot::plot(names, runs, options);


    return 0;

}

