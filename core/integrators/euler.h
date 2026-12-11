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
 * @brief Advances the state in place with a forward Euler step.
 * @tparam Real Scalar type used for the state and derivatives.
 * @param[in,out] state Components to advance by dt times their derivatives.
 * @param evaluate Function callback to evaluate derivatives evaluated at the beginning of the step.
 * @param dt Duration of the step.
 * @throws std::invalid_argument If the buffer lengths differ.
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
