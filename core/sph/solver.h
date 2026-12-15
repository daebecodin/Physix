#pragma once

/**
 * @file
 * @brief Common interface for Physix SPH derivative evaluators.
 */

#include <array>
#include <cstddef>
#include <limits>
#include <span>
#include <string_view>
#include <vector>

namespace sph
{
    /** @brief One SPH particle at the current integrator stage. */
    struct SphParticle
    {
        std::array<double, 3> position {};
        std::array<double, 3> velocity {};
        double mass {}; ///< Finite, positive mass.
        double internal_energy {}; ///< Specific internal energy, in energy per unit mass.
        std::size_t material {}; ///< Material ID interpreted by the selected solver.
    };

    /** @brief Hydrodynamic derivatives and diagnostics for one SPH particle. */
    struct ParticleEvaluation
    {
        double density {};
        double pressure {};
        double sound_speed {};
        std::array<double, 3> acceleration {}; ///< Hydrodynamic acceleration.
        double energy_rate {}; ///< Time derivative of specific internal energy.
        double velocity_divergence {};
        double smoothing_length {}; ///< Kernel scale at this stage, or zero if omitted by the solver.
    };

    /** @brief Results in the same order as the input particles. */
    struct Evaluation
    {
        std::vector<ParticleEvaluation> particles;
        double suggested_dt = std::numeric_limits<double>::infinity(); ///< Recommended upper timestep bound.
    };

    /** @brief Evaluates SPH terms for a trial state owned by the caller. */
    class Solver
    {
        public:
            virtual ~Solver() = default;

            /** @brief Returns the display name of the SPH formulation. */
            virtual std::string_view name() const = 0;

            /**
             * @brief Computes hydrodynamic derivatives and diagnostics for one stage.
             * @param particles Trial positions, velocities, masses, energies and material IDs.
             * @return Results in input order and a timestep suggestion for the caller.
             */
            virtual Evaluation evaluate(std::span<const SphParticle> particles) const = 0;
    };
}
