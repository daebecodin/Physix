#pragma once

/** @file
 * @brief Ideal-gas SPH with density-dependent smoothing lengths.
 */

#include "sph/sph.h"

namespace sph
{
    /** @brief Bounds and convergence settings for the smoothing-length solve. */
    struct AdaptiveHOptions
    {
        double min_smoothing_length {}; ///< Positive lower bound in simulation length units.
        double max_smoothing_length {}; ///< Finite upper bound in the same units.
        double eta = 1.2; ///< Ratio of smoothing length to mean particle spacing.
        double relative_tolerance = 1e-8; ///< Relative tolerance on the density constraint.
        std::size_t max_iterations = 128; ///< Maximum density evaluations per particle.
    };

    /** @brief Density–energy SPH with per-particle smoothing and grad-h corrections. */
    class AdaptiveHSolver final : public Solver
    {
        public:
            /**
             * @brief Creates an adaptive ideal-gas solver with explicit smoothing bounds.
             * @param smoothing Bounds and convergence settings for the smoothing solve.
             * @param hydro Gas and timestep settings. Its smoothing length seeds the solve.
             * @throws std::invalid_argument For invalid smoothing or hydrodynamic settings.
             * @throws std::overflow_error If a kernel normalization cannot be represented.
             */
            explicit AdaptiveHSolver(AdaptiveHOptions smoothing, Options hydro = {});

            /** @copydoc Solver::name */
            std::string_view name() const override { return "Adaptive-h SPH"; }

            /**
             * @brief Solves density and smoothing length, then evaluates the gas derivatives.
             * @details Each trial state reconstructs its own smoothing lengths. Particles
             * limited by a smoothing bound use that fixed length and a unit grad-h correction.
             * @param particles Trial gas state in the caller's unit system.
             * @return Per-particle derivatives, smoothing lengths, and a timestep limit.
             * @throws std::runtime_error If a bracketed smoothing solve fails to converge.
             */
            Evaluation evaluate(std::span<const SphParticle> particles) const override;

        private:
            AdaptiveHOptions smoothing_;
            Options hydro_;
    };
}
