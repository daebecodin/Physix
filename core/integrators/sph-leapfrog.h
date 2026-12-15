#pragma once

/**
 * @file
 * @brief Shared-step integration with gravity kicks around a hydrodynamic midpoint step.
 */

#include "integrators/leapfrog.h"

namespace math
{
    /** @brief Advances gravity with half-kicks and evolves drift and gas together with midpoint RK2. */
    class SphLeapfrogIntegrator final : public LeapfrogIntegrator
    {
        public:
            /** @brief Returns the name used by plots and integration benchmarks. */
            std::string_view name() const override { return "SPH Leapfrog"; }

            /**
             * @brief Advances one shared step by applying two gravity kicks around a hydro step.
             * @details With a single gravity-only callback the inherited step() uses ordinary Leapfrog.
             * @param[in,out] state Packed particle state, committed after the full split step succeeds.
             * @param evaluate Separate gravity and drift-plus-hydrodynamics callbacks.
             * @param dt Finite, positive timestep in simulation units.
             * @return The timestep used and the same value for the next proposal.
             * @throws std::invalid_argument If the timestep or either callback is invalid.
             */
            StepResult step_split(std::span<double> state, const SplitDerivatives& evaluate, double dt) const override;
    };
}
