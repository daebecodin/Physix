#include "demo/presets/debris_presets.h"
#include "math/numerical.h"

#include <numbers>
#include <random>

namespace Physix::Debris
{
    System<double> build_moon_disk()
    {
        System<double> system(1.0, 0.0);
        system.set_gravity_solver(GravitySolver::BarnesHut);
        system.set_barnes_hut_opening_angle(0.4);
        system.set_gravity_softening(gravity_softening);
        system.add({"Primary", 1.0, 1.0});

        constexpr std::size_t count = 512;
        constexpr double mass = 0.075 / count;
        const double particle_radius = 1.25 * std::cbrt(mass);
        std::mt19937 random(2026);
        std::uniform_real_distribution<double> unit(0.0, 1.0);
        while (system.size() <= count)
        {
            const double radius = std::sqrt(std::lerp(3.1 * 3.1, 4.6 * 4.6, unit(random)));
            const double angle = 2.0 * std::numbers::pi * unit(random);
            const double dx = std::cos(angle), dy = std::sin(angle);
            const double x = radius * dx, y = radius * dy;
            const auto xs = system.x(), ys = system.y();
            bool overlaps = false;
            for (std::size_t i = 1; i < system.size() && !overlaps; ++i)
            {
                overlaps = math::squaredMagnitude(x - xs[i], y - ys[i]) < 4 * particle_radius * particle_radius;
            }
            if (overlaps)
            {
                continue;
            }
            const double speed = std::sqrt(1.0 / radius);
            system.add_debris({"Debris", mass, particle_radius, {x, y, 0.0}, {-dy * speed, dx * speed, 0.0}});
        }
        return system;
    }

    System<double> build_tidal_disruption()
    {
        System<double> system(1.0, 0.0);
        system.set_gravity_softening(gravity_softening);
        system.add({"Primary", 1.0, 1.0});
        // Start at apoapsis with a close pass outside the planet's surface.
        const double speed = std::sqrt(2.0 / 8.0 - 2.0 / (8.0 + 1.8));
        for (const auto& particle : make_particle_body({8.0, 0.0, 0.0}, {0.0, speed, 0.0}, 0.012, 0.43))
        {
            system.add_debris(particle);
        }
        return system;
    }
}
