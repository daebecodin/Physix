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

int main() 
{
    const Preset preset = Preset::SolarSystem;
    auto system = System<double>::build_preset(preset);

    const EulerIntegrator euler;
    const LeapfrogIntegrator leapfrog;

    int y1 {3650};
    int y200 {730'500};

    const std::array runs
    {
        record_position(system, euler, 0.1, y200, 5),
        record_position(system, leapfrog, 0.1, y200, 5)
    };

    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";

    Physix::Plot::plot_runs(runs, options);
    return 0;

}
