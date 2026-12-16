#include "demo/presets/catalog.h"
#include "demo/presets/debris_presets.h"
#include "demo/presets/solar_system_bodies.h"
#include "orbit/circular_belt.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <ranges>
#include <stdexcept>

namespace Physix::Demo
{
    namespace initial = Physix::InitialConditions;

    namespace
    {
        constexpr std::size_t leapfrog = 1;
        constexpr double default_gravity_softening = 0.35;

        constexpr std::array catalog {
            PresetInfo{.id = Preset::SolarSystem, .name = "Solar System", .units = UnitSystem::SolarDays},
            PresetInfo{.id = Preset::SunEarth, .name = "Sun–Earth", .units = UnitSystem::SolarDays},
            PresetInfo{.id = Preset::EarthMoon, .name = "Earth–Moon", .units = UnitSystem::SolarDays},
            PresetInfo{Preset::Empty, "Empty workspace"},
            PresetInfo{Preset::Binary, "Binary orbit"},
            PresetInfo{.id = Preset::MoonDisk, .name = "Moon-forming disk", .timestep = Debris::timestep,
                       .speed = 8.0, .method = leapfrog, .smooth_debris = true},
            PresetInfo{.id = Preset::TracerDisk, .name = "Tracer disk", .timestep = 0.1,
                       .speed = 18.0, .method = leapfrog, .tracer_disk = true},
            PresetInfo{Preset::TidalDisruption, "Tidal disruption", Debris::timestep, 8.0, leapfrog},
            PresetInfo{.id = Preset::AsteroidBelt, .name = "Asteroid Belt", .timestep = 1.0 / 120.0,
                       .units = UnitSystem::SolarYears}
        };

        System<double> default_system()
        {
            System<double> system(1.0, 0.0);
            system.set_gravity_softening(default_gravity_softening);
            system.set_barnes_hut_opening_angle(0.4);
            return system;
        }

        System<double> build_tracer_disk(std::size_t count)
        {
            if (count >= std::vector<ParticleInitialConditions>{}.max_size())
            {
                throw std::length_error("The requested tracer disk exceeds the available body storage.");
            }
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

    std::span<const PresetInfo> preset_catalog()
    {
        return catalog;
    }

    const PresetInfo& preset_info(Preset id)
    {
        const auto entry = std::ranges::find(catalog, id, &PresetInfo::id);
        if (entry == catalog.end())
        {
            throw std::invalid_argument("Unknown initial-condition preset.");
        }
        return *entry;
    }

    const PresetInfo* find_preset(std::string_view name)
    {
        const auto entry = std::ranges::find(catalog, name, &PresetInfo::name);
        return entry == catalog.end() ? nullptr : &*entry;
    }

    std::span<const ParticleInitialConditions> solar_bodies(Preset id)
    {
        switch (id)
        {
            case Preset::SolarSystem:
                return initial::SolarSystem;
            case Preset::SunEarth:
            {
                static const std::array bodies {initial::Sun, initial::Earth};
                return bodies;
            }
            case Preset::EarthMoon:
            {
                static const std::array bodies {initial::Earth, initial::Moon};
                return bodies;
            }
            default:
                throw std::invalid_argument("Expected a solar initial-condition preset.");
        }
    }

    System<double> build_preset(Preset id, PresetOptions options)
    {
        switch (id)
        {
            case Preset::SolarSystem:
            case Preset::SunEarth:
            case Preset::EarthMoon:
                return System<double>::build(solar_bodies(id), initial::G, initial::C);
            case Preset::Empty:
                return default_system();
            case Preset::Binary:
            {
                const double speed = std::sqrt(600.0 / 480.0);
                auto system = default_system();
                system.add({"Primary", 600, 15, {-120, 0}, {0, -speed}});
                system.add({"Secondary", 600, 15, {120, 0}, {0, speed}});
                return system;
            }
            case Preset::MoonDisk:
                return Debris::build_moon_disk();
            case Preset::TracerDisk:
                return build_tracer_disk(options.tracer_count.value_or(default_disk_tracers));
            case Preset::TidalDisruption:
                return Debris::build_tidal_disruption();
            case Preset::AsteroidBelt:
                return orbit::build_circular_belt({
                    .primary = {"Sun", 1.0},
                    .G = 4.0 * std::numbers::pi * std::numbers::pi,
                    .inner_radius = 2.0,
                    .outer_radius = 3.5,
                    .tracer_count = options.tracer_count.value_or(128)
                });
        }
        throw std::invalid_argument("Unknown initial-condition preset.");
    }
}
