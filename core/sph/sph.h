#pragma once

/**
 * @file
 * @brief Fixed-smoothing-length SPH for three-dimensional ideal gases.
 */

#include "sph/solver.h"

#include <unordered_map>

namespace sph
{
    /** @brief Parameters for the fixed-h, standard SPH equations. */
    struct Options
    {
        double smoothing_length = 1.0; ///< Common h. The kernel support extends to 2h.
        double viscosity_alpha = 1.5; ///< Linear coefficient of Monaghan viscosity.
        double viscosity_beta = 3.0; ///< Quadratic coefficient of Monaghan viscosity.
        double courant_number = 0.2; ///< Multiplier for the sound-speed timestep limit.
        double divergence_factor = 0.005; ///< Multiplier for the divergence timestep limit.
        /// Ideal-gas gamma by material ID. Each gamma must exceed one.
        std::unordered_map<std::size_t, double> adiabatic_indices {{0, 5.0 / 3.0}};
    };

    /**
     * @brief Standard SPH for ideal gases with one fixed smoothing length.
     * @details Uses OpenSPH's density summation, standard pressure force and work,
     * and Monaghan viscosity. The caller owns gravity and time integration.
     */
    class FixedHSolver final : public Solver
    {
        public:
            /**
             * @brief Creates a solver with fixed resolution and material settings.
             * @param options Smoothing length, materials, viscosity and timestep factors.
             * @throws std::invalid_argument For invalid smoothing, viscosity or timestep settings.
             * @throws std::overflow_error If the kernel normalization cannot be represented.
             */
            explicit FixedHSolver(Options options = {});

            /** @copydoc Solver::name */
            std::string_view name() const override { return "Fixed-h SPH"; }

            /**
             * @brief Evaluates the fixed-h ideal-gas derivatives using exact octree neighbors.
             * @details Builds one tree from the trial positions for both the density and force passes.
             * @param particles Gas particles in a consistent unit system. Each material ID
             * must have a finite adiabatic index greater than one in the solver options.
             * @return Derivatives and the minimum of the sound-speed and divergence limits.
             * @throws std::invalid_argument For invalid particle data or material settings.
             * @throws std::overflow_error If the state or derivatives cannot be represented.
             */
            Evaluation evaluate(std::span<const SphParticle> particles) const override;

        private:
            Options options_;
            double normalization_;
    };

    /**
     * @brief Evaluates the normalized three-dimensional cubic spline W(r, h).
     * @param distance Nonnegative separation in length units.
     * @param smoothing_length Positive smoothing length h in the same units.
     * @return Kernel weight in inverse volume, zero at and beyond 2h.
     * @throws std::invalid_argument If either argument is invalid.
     * @throws std::overflow_error If the normalization cannot be represented.
     */
    double kernel(double distance, double smoothing_length);

    /**
     * @brief Evaluates a trial state with a temporary FixedHSolver.
     * @param particles Gas state for the current stage. The caller owns this state.
     * @param options Smoothing length, ideal-gas materials, viscosity and timestep factors.
     * @return Hydrodynamic results and a timestep suggestion for the caller's integrator.
     * @throws std::invalid_argument For invalid options or particles, including unknown materials.
     * @throws std::overflow_error If the computed state or derivatives cannot be represented.
     */
    Evaluation evaluate(std::span<const SphParticle> particles, const Options& options = {});
}
