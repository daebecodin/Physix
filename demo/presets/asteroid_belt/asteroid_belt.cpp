/*
 * 
 */

#include "demo/presets/preset.h"
#include "system.h"
#include "core/orbit/circular_belt.h"
#include <numbers>

namespace Physix::AsteroidBelt
{
    System<double> build_asteroid_belt(Demo::PresetOptions options)
    {
        const double inner_radius = options.inner_radius.value_or(2.0);
        const double outer_radius = options.outer_radius.value_or(3.5);
        const std::size_t tracer_count = options.tracer_count.value_or(128);

        return orbit::build_circular_belt({
                .primary = {"Sun", 1.0},
                .G = 4.0 * std::numbers::pi * std::numbers::pi,
                .inner_radius = inner_radius,
                .outer_radius = outer_radius,
                .tracer_count = tracer_count
                });
    }
}
