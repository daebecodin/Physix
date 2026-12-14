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
#include <string_view>
#include <vector>

int main() 
{
    const Preset preset = Preset::SolarSystem;
    auto system = System<double>::build_preset(preset);

    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;

    int y1 {3650};
    int y200 {730'500};

    const std::array runs
    {
        record_position(system, euler, 0.1, y200, 5),
        record_position(system, leapfrog, 0.1, y200, 5)
    };
    const std::vector<std::string_view> names {"Forward Euler", "Leapfrog"};

    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";

    Physix::Plot::plot_runs(names, runs, options);
    return 0;

}
