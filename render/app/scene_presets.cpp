#include "scene_presets.h"

#include "orbit/circular_belt.h"
#include "system/debris_presets.h"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <stdexcept>

namespace Physix::Render::presets
{
    namespace
    {
        constexpr std::size_t leapfrog = 1;

        System<double> default_system()
        {
            System<double> system(1.0, 0.0);
            system.set_gravity_softening(default_gravity_softening);
            system.set_barnes_hut_opening_angle(0.4);
            return system;
        }
    }

    const ScenePreset empty {
        .name = "Empty workspace",
        .build = [](std::size_t) { return default_system(); }
    };

    const ScenePreset binary {
        .name = "Binary orbit",
        .build = [](std::size_t) {
            const double speed = std::sqrt(600.0 / 480.0);
            auto system = default_system();
            system.add({"Primary", 600, 15, {-120, 0}, {0, -speed}});
            system.add({"Secondary", 600, 15, {120, 0}, {0, speed}});
            return system;
        }
    };

    const ScenePreset moon_disk {
        .name = "Moon-forming disk",
        .build = [](std::size_t) { return Debris::build_moon_disk(); },
        .timestep = Debris::timestep,
        .speed = 8.0,
        .method = leapfrog,
        .smooth_debris = true
    };

    const ScenePreset tracer_disk {
        .name = "Tracer disk",
        .build = [](std::size_t count) {
            if (count >= std::vector<ParticleInitialConditions>{}.max_size())
                throw std::length_error("The requested tracer disk exceeds the available body storage.");
            const orbit::CircularBeltParams params {
                .primary = {"Primary", 1000.0, 1.25},
                .G = 1.0,
                .inner_radius = 24.0,
                .outer_radius = 150.0,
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
                    component *= scale;
                belt.set_particle_state(id, position, velocity, 0.0, 0.20);
            }
            belt.set_gravity_solver(GravitySolver::BarnesHut);
            belt.set_barnes_hut_opening_angle(0.4);
            belt.set_gravity_softening(default_gravity_softening);
            return belt;
        },
        .timestep = 0.1,
        .speed = 18.0,
        .method = leapfrog,
        .tracer_disk = true
    };

    const ScenePreset tidal_disruption {
        .name = "Tidal disruption",
        .build = [](std::size_t) { return Debris::build_tidal_disruption(); },
        .timestep = Debris::timestep,
        .speed = 8.0,
        .method = leapfrog
    };
}
