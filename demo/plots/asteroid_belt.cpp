/**
 * @file
 * @brief Records a circular asteroid belt and plays it in one plot window.
 */

#include "integrators/leapfrog.h"
#include "demo/presets/catalog.h"
#include "plot/animation.h"
#include "system/simulation.h"
#include "demo/presets/asteroid_belt/asteroid_belt.h"
#include <string>

/** @brief Sets up the belt, records its orbits, and displays the recorded frames. */
int main()
{
    namespace demo = Physix::Demo;
    namespace plot = Physix::Plot;

    const auto& preset = Physix::Presets::AsteroidBelt;
    const auto system = preset.build({});

    const math::LeapfrogIntegrator leapfrog;

    // Advance 20 simulated years and save one position frame per tenth of a year.
    const auto history = record_position({
        .name = preset.name,
        .system = system,
        .integrator = leapfrog,
        .dt = preset.timestep,
        .steps = 2'400,
        .save_every = 12
    });

    // The initial image is frame zero of the same plot that plays the other frames.
    plot::animate(history, {
        .plot = {
            .dimension = plot::Dimension::ThreeD,
                /*
                 * ImGui and Matplot++ accepts a c-style string
                 *
                 * the name field is string_view type
                 */

            .title = std::string(preset.name),
            .x_label = "x (AU)",
            .y_label = "y (AU)",
            .z_label = "z (AU)",
            .marker_size = 3.0f
        },
        .playback_seconds = 8.0
    });
}
