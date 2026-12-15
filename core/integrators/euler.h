#pragma once

/**
 * @file
 * @brief Forward Euler integration of a state buffer.
 */

#include <span>
#include <stdexcept>
#include "integrator.h"
#include <vector>

namespace math
{
    class EulerIntegrator : public Integrator
    {
        public:
            std::string_view name() const override { return "Forward Euler"; }

            /**
             * @brief Advances the state in place by one forward Euler step.
             * @details Calls evaluate once using the starting state, then applies
             * the resulting derivatives to the state.
             * @param[in,out] state State at the start of the step, updated in place.
             * @param[in] evaluate Callback that fills the derivative buffer for the supplied state.
             * @param[in] dt Duration of the step.
             * @throws std::bad_function_call If evaluate is empty.
             */
            StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;
    };
}
