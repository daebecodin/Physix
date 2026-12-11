#pragma once

/**
 * @file
 * @brief Forward Euler integration of a state buffer.
 */

#include <span>
#include <stdexcept>
#include "integrator.h"
#include <vector>

class EulerIntegrator : public Integrator
{
    public:

        /**
         * @brief Advances the state in place by one forward Euler step.
         * @details Calls evaluate once using the starting state, then applies
         * the resulting derivatives to the state.
         * @param[in,out] state State at the start of the step, updated in place.
         * @param[in] evaluate Callback that fills the derivative buffer for the supplied state.
         * @param[in] dt Duration of the step.
         * @throws std::bad_function_call If evaluate is empty.
         */
        inline void step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;
};


inline void EulerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
{
    std::vector<double> derivatives(state.size());
    evaluate(state, derivatives);

    for (std::size_t i = 0; i < state.size(); ++i)
        state[i] += dt * derivatives[i];
}
