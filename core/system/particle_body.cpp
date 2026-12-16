#include "system/particle_body.h"
#include "math/numerical.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Physix::Debris
{
    std::vector<ParticleInitialConditions> make_particle_body(const std::array<double, 3>& position,
                                                              const std::array<double, 3>& velocity,
                                                              double mass, double radius)
    {
        const auto finite = [](double value) { return std::isfinite(value); };
        if (!finite(mass) || mass <= 0.0 || !finite(radius) || radius <= 0.0 ||
            !std::ranges::all_of(position, finite) || !std::ranges::all_of(velocity, finite))
        {
            throw std::invalid_argument("A particle body needs finite coordinates and positive mass and radius.");
        }

        constexpr std::size_t count = 200;
        std::vector<std::array<double, 2>> offsets;
        for (int row = -10; row <= 10; ++row)
        {
            for (int column = -10; column <= 10; ++column)
            {
                offsets.push_back({column + 0.5 * (row % 2), row * std::sqrt(3.0) / 2.0});
            }
        }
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
        {
            throw std::invalid_argument("Particle body lies outside the supported coordinate or mass range.");
        }
        std::vector<ParticleInitialConditions> particles;
        particles.reserve(count);
        for (const auto& [x, y] : offsets)
        {
            const std::array center {position[0] + x * spacing, position[1] + y * spacing, position[2]};
            if (!std::ranges::all_of(center, finite))
            {
                throw std::invalid_argument("Particle body lies outside the supported coordinate range.");
            }
            particles.push_back({"Debris", particle_mass, spacing * 0.5, center, velocity});
        }
        return particles;
    }

}
