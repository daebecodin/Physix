#include "system/debris_presets.h"
#include "math/numerical.h"

#include <numbers>
#include <random>

namespace Physix::Debris
{
    std::vector<ParticleInitialConditions> make_particle_body(const std::array<double, 3>& position,
                                                              const std::array<double, 3>& velocity,
                                                              double mass, double radius)
    {
        const auto finite = [](double value) { return std::isfinite(value); };
        if (!finite(mass) || mass <= 0.0 || !finite(radius) || radius <= 0.0 ||
            !std::ranges::all_of(position, finite) || !std::ranges::all_of(velocity, finite))
            throw std::invalid_argument("A particle body needs finite coordinates and positive mass and radius.");

        constexpr std::size_t count = 200;
        std::vector<std::array<double, 2>> offsets;
        for (int row = -10; row <= 10; ++row)
            for (int column = -10; column <= 10; ++column)
                offsets.push_back({column + 0.5 * (row % 2), row * std::sqrt(3.0) / 2.0});
        std::ranges::stable_sort(offsets, {}, [](const auto& offset) {
            return math::squaredMagnitude(offset[0], offset[1]);
        });
        offsets.resize(count);
        double center_x = 0.0, center_y = 0.0;
        for (const auto& [x, y] : offsets)
        {
            center_x += x * (1.0 / count);
            center_y += y * (1.0 / count);
        }
        double extent = 0.0;
        for (auto& [x, y] : offsets)
        {
            x -= center_x;
            y -= center_y;
            extent = std::max(extent, std::sqrt(math::squaredMagnitude(x, y)));
        }

        const double spacing = radius / (extent + 0.5);
        const double particle_mass = mass / count;
        if (!(particle_mass > 0.0 && spacing * 0.5 > 0.0))
            throw std::invalid_argument("Particle body lies outside the supported coordinate or mass range.");
        std::vector<ParticleInitialConditions> particles;
        particles.reserve(count);
        for (const auto& [x, y] : offsets)
        {
            const std::array center {position[0] + x * spacing, position[1] + y * spacing, position[2]};
            if (!std::ranges::all_of(center, finite))
                throw std::invalid_argument("Particle body lies outside the supported coordinate range.");
            particles.push_back({"Debris", particle_mass, spacing * 0.5, center, velocity});
        }
        return particles;
    }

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
                overlaps = math::squaredMagnitude(x - xs[i], y - ys[i]) < 4 * particle_radius * particle_radius;
            if (overlaps)
                continue;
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
            system.add_debris(particle);
        return system;
    }
}
