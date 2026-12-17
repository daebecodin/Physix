#include "demo/two_body_system.h"
#include "integrators/leapfrog.h"
#include "plot/paths.h"
#include "system/simulation.h"

int main()
{
    namespace demo = Physix::Demo;
    namespace plot = Physix::Plot;

    const auto system = demo::make_two_body_system();

    const math::LeapfrogIntegrator integrator;


    const RecordParams history_builder
    {
        .name = "Two-body orbit", 
            .system = system, 
            .integrator = integrator,
            .dt = demo::two_body_timestep, 
            .steps = 1'200, 
            .save_every = 5,
    };
    const auto history = record_position(history_builder);


    const std::string_view name = "";
    const std::vector<plot::Trajectory> paths = plot::make_paths(history.snapshots);
    const plot::Options options
    {
        .dimension = plot::Dimension::TwoD, 
            .title = "Two-body orbit",
            .x_label = "x", 
            .y_label = "y"
    };
    plot::trajectory(name, paths, options);
}
