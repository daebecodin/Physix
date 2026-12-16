/**
 * @file
 * @brief Creates a seeded annulus of circular orbits around one primary.
 */

#include "orbit/circular_belt.h"
#include "math/numerical.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>

namespace orbit
{
    namespace
    {
        /** @brief Checks that all components of an XYZ vector are finite. */
        bool finite_coordinates(const std::array<double, 3>& coordinates)
        {
            return std::ranges::all_of(coordinates, [](double value) { return std::isfinite(value); });
        }

        /**
         * @brief Checks the primary and sampling range before setting up the belt.
         * @param params Primary, system constants, and radius limits.
         * @param mu Gravitational parameter G times the primary mass.
         * @param inner_squared Squared inner radius used for area sampling.
         * @param outer_squared Squared outer radius used for area sampling.
         * @throws std::invalid_argument If the inputs cannot define a finite circular belt.
         */
        void validate_belt(const CircularBeltParams& params, double mu, double inner_squared, double outer_squared)
        {
            const auto& primary = params.primary;
            // Check the squared bounds so the sampling range remains distinct and representable.
            if (!math::positive_finite(mu) || params.G <= 0.0 || primary.mass <= 0.0 ||
                !math::nonnegative_finite(params.C, primary.radius) ||
                !finite_coordinates(primary.position) || !finite_coordinates(primary.velocity) ||
                params.inner_radius <= 0.0 || params.outer_radius <= params.inner_radius || inner_squared == 0.0 ||
                !std::isfinite(outer_squared) || !(outer_squared > inner_squared))
            {
                throw std::invalid_argument("Circular belt requires a finite primary, positive gravity, and increasing radii.");
            }
        }

        /**
         * @brief Computes one massless tracer's circular state in system coordinates.
         * @param primary Central body's initial position and velocity.
         * @param mu Gravitational parameter G times the primary mass.
         * @param radius Orbital radius measured from the primary.
         * @param angle Orbital phase in radians measured from the positive X axis.
         * @return Tracer position and tangential velocity in the system frame.
         * @throws std::invalid_argument If the coordinates are nonfinite or coincide with the primary.
         */
        ParticleInitialConditions make_circular_tracer(const ParticleInitialConditions& primary,
                                                        double mu, double radius, double angle)
        {
            const auto& [x, y, z] = primary.position;
            const auto& [vx, vy, vz] = primary.velocity;
            const double cos_angle = std::cos(angle);
            const double sin_angle = std::sin(angle);
            const double speed = std::sqrt(mu / radius);

            // Compute the circular state relative to the primary, then shift to system coordinates.
            ParticleInitialConditions tracer
            {
                .name = "Asteroid",
                .mass = 0.0,
                .position = {x + radius * cos_angle, y + radius * sin_angle, z},
                .velocity = {vx - speed * sin_angle, vy + speed * cos_angle, vz}
            };
            if (!finite_coordinates(tracer.position) || !finite_coordinates(tracer.velocity) ||
                tracer.position == primary.position)
            {
                throw std::invalid_argument("Circular tracer state is outside the representable range.");
            }

            return tracer;
        }
    }

    System<double> build_circular_belt(const CircularBeltParams& params)
    {
        const auto& [primary, G, inner_radius, outer_radius, tracer_count, seed, C] = params;
        const double mu = G * primary.mass;
        const double inner_squared = inner_radius * inner_radius;
        const double outer_squared = outer_radius * outer_radius;
        validate_belt(params, mu, inner_squared, outer_squared);

        System<double> system(G, C);
        system.add(primary);

        std::mt19937 generator(seed);
        std::uniform_real_distribution<double> area_coordinate(inner_squared, outer_squared);
        std::uniform_real_distribution<double> azimuth(0.0, 2.0 * std::numbers::pi);
        for (std::size_t i = 0; i < tracer_count; ++i)
        {
            // Uniform radius squared gives uniform surface density in the annulus.
            const double radius = std::sqrt(area_coordinate(generator));
            const double angle = azimuth(generator);
            system.add(make_circular_tracer(primary, mu, radius, angle));
        }

        return system;
    }
}
