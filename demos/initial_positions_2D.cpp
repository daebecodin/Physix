/*
 * 
 */
#include "integrators/leapfrog.h"
#include "simulation.h"
#include "system.h"
#include "integrators/euler.h"
#include "system.h"
#include "plot/plot_runs.h"

#include <array>
#include <format>
#include <string_view>
#include <vector>

int main() 
{
    const Preset preset = Preset::SolarSystem;
    auto system = System<double>::build_preset(preset);

    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;

    std::size_t y200 {730'500};
    const size_t save_every = 5;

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
        .name = leapfrog.name(),
            .system = system,
            .integrator = leapfrog,
            .dt = 0.1,
            .steps = y200,
            .save_every = save_every

    };

    const std::array runs
    {
        record_position(sys_euler),
            record_position(sys_leapfrog)
    };
    const std::vector<std::string_view> names {sys_euler.name, sys_leapfrog.name};

    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    options.show_legend = true;
    for (const auto& body : Physix::InitialConditions::SolarSystem)
        options.points.push_back({.label = body.name, .tooltip = std::format("Mass {:.6g} solar masses", body.mass)});
    Physix::Plot::plot(names, runs, options);

    return 0;

}
