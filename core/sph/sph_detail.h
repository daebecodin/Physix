#pragma once

/** @file
 * @brief Internal kernel and thermodynamic functions shared by the SPH solvers.
 */

#include "sph/sph.h"

namespace math { class Octree; }

namespace sph::detail
{
    /** @brief Returns the cubic spline normalization 1/(pi h^3). */
    double kernel_normalization(double h);

    /** @brief Evaluates the spline shape at q = distance / h. */
    constexpr double kernel_shape(double q)
    {
        if (q < 1.0)
        {
            return 1.0 + q * q * (-1.5 + 0.75 * q);
        }
        if (q < 2.0)
        {
            const double tail = 2.0 - q;
            return 0.25 * tail * tail * tail;
        }
        return 0.0;
    }

    /** @brief Evaluates the shape derivative divided by q for q < 2. */
    constexpr double kernel_gradient_factor(double q)
    {
        // Cancel q analytically in the inner branch so coincident particles have zero gradient.
        if (q < 1.0)
        {
            return -3.0 + 2.25 * q;
        }

        const double tail = 2.0 - q;
        return -0.75 * tail * tail / q;
    }

    /** @brief Returns each component of a minus b. */
    std::array<double, 3> difference(const std::array<double, 3>& a, const std::array<double, 3>& b);

    /** @brief Validates gas velocity, mass, and specific internal energy. */
    void validate_gas_particle(const SphParticle& particle);

    /** @brief Validates viscosity and timestep coefficients. */
    void validate_hydrodynamics(const Options& options);

    /** @brief Builds the octree in trial particle order. */
    math::Octree build_neighbor_tree(std::span<const SphParticle> particles);

    /** @brief Uses the ideal-gas material to reconstruct pressure and sound speed. */
    void compute_thermodynamics(std::span<const SphParticle> particles, std::span<ParticleEvaluation> samples,
                                const std::unordered_map<std::size_t, double>& adiabatic_indices);

    /** @brief Computes the standard Monaghan term with separation scaled by mean h. */
    double standard_viscosity(const ParticleEvaluation& left, const ParticleEvaluation& right,
                              const Options& options, double q, double velocity_along_separation);

    /** @brief Applies pressure work and selects the smallest per-particle timestep. */
    double finish_energy_and_timestep(std::span<ParticleEvaluation> samples, const Options& options);
}
