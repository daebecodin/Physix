#pragma once

/**
 * @file
 * @brief Samples SPH gas properties for diagnostics and rendering.
 */

#include "sph/solver.h"

#include <span>
#include <vector>

namespace sph
{
    /** @brief A gas particle and its reconstructed properties at one instant. */
    struct GasSample
    {
        SphParticle particle; ///< Position, velocity, mass, specific internal energy, and material.
        double density {};
        double pressure {};
        double smoothing_length {}; ///< Kernel scale used to evaluate this sample.
    };

    /** @brief One timestamped snapshot of gas properties in sampling order. */
    struct GasSnapshot
    {
        double time {}; ///< Simulation time in the caller's units.
        std::vector<GasSample> particles;
    };

    /**
     * @brief Evaluates gas properties for a single frame with the selected SPH solver.
     * @param solver SPH formulation used to reconstruct density and pressure.
     * @param particles Gas state at the sampled instant, in the desired output order.
     * @param time Simulation time corresponding to the supplied state.
     * @return An owning snapshot with one sample per input particle.
     * @throws std::logic_error If the solver returns a different particle count.
     */
    GasSnapshot sample_gas(const Solver& solver, std::span<const SphParticle> particles, double time);
}
