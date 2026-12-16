/**
 * @file
 * @brief Records a circular asteroid belt and plays it in one plot window.
 */

#include "integrators/leapfrog.h"
#include "orbit/circular_belt.h"
#include "plot/animation.h"
#include "system/simulation.h"

#include <numbers>

/** @brief Sets up the belt, records its orbits, and displays the recorded frames. */
int main()
{
    // In AU, years, and solar masses, these settings give a one-year orbit at 1 AU.
    const orbit::CircularBeltParams belt
    {
        .primary = {.name = "Sun", .mass = 1.0},
        .G = 4.0 * std::numbers::pi * std::numbers::pi,
        .inner_radius = 2.0,
        .outer_radius = 3.5,
        .tracer_count = 128
    };
    const auto system = orbit::build_circular_belt(belt);
    const math::LeapfrogIntegrator leapfrog;

    // Advance 20 simulated years and save one position frame per tenth of a year.
    const auto history = record_position({
        .name = "Asteroid Belt",
        .system = system,
        .integrator = leapfrog,
        .dt = 1.0 / 120.0,
        .steps = 2'400,
        .save_every = 12
    });

    // The initial image is frame zero of the same plot that plays the other frames.
    Physix::Plot::animate(history, {
        .plot = {
            .dimension = Physix::Plot::Dimension::ThreeD,
            .title = "Asteroid Belt",
            .x_label = "x (AU)",
            .y_label = "y (AU)",
            .z_label = "z (AU)",
            .marker_size = 3.0f
        },
        .playback_seconds = 8.0
    });
}
