/*
 * 
 */

#include "core/system/system.h"
#include "demo/presets/tracer_disk/tracer_disk.h"
#include "demo/presets/preset.h"
#include "orbit/circular_belt.h"

#include <ranges>

namespace Physix::TracerDisk 
{
    System<double> build_tracer_disk(Demo::PresetOptions options)
    {

        constexpr double default_gravity_softening = 0.35;
        const std::size_t count = options.tracer_count.value_or(Demo::default_disk_tracers);

        if (count >= std::vector<ParticleInitialConditions>{}.max_size())
        {
            throw std::length_error("The requested tracer disk exceeds the available body storage.");
        }

        const orbit::CircularBeltParams params {
            .primary = {"Primary", 1000.0, 1.25},
                .G = 1.0,
                .inner_radius = options.inner_radius.value_or(24.0),
                .outer_radius = options.outer_radius.value_or(150.0),
                .tracer_count = count
        };

        auto belt = orbit::build_circular_belt(params);

        const auto ids = belt.particle_batch().ids();
        for (const ParticleId id : ids | std::views::drop(1))
        {
            const auto position = belt.position(id);
            auto velocity = belt.velocity(id);
            const auto [x, y, z] = position;
            const double r2 = x * x + y * y + z * z;

            // Match the circular speed to the softened force used during integration.
            const double scale = std::pow(r2 / (r2 + default_gravity_softening * default_gravity_softening), 0.75);
            for (double& component : velocity)
            {
                component *= scale;
            }

            belt.set_particle_state(id, position, velocity, 0.0, 0.20);
        }

        belt.set_gravity_solver(GravitySolver::BarnesHut);
        belt.set_barnes_hut_opening_angle(0.4);
        belt.set_gravity_softening(default_gravity_softening);
        return belt;
    }
}
