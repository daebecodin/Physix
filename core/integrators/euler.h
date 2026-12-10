#pragma once

/**
 * @file
 * @brief Forward Euler integration of a state buffer.
 */

#include <span>
#include <stdexcept>
#include "integrator.h"

class EulerIntegrator : public Integrator
{
    public:

/**
 * @brief Advances the state in place with a forward Euler step.
 * @tparam Real Scalar type used for the state and derivatives.
 * @param[in,out] state Components to advance by dt times their derivatives.
 * @param derivatives Derivatives evaluated at the beginning of the step.
 * @param dt Duration of the step.
 * @throws std::invalid_argument If the buffer lengths differ.
 */
        inline void step(std::span<double>, std::span<const double>, double) const override;
};


inline void EulerIntegrator::step(std::span<double> state, std::span<const double> derivatives, double dt) const
{
    if (state.size() != derivatives.size())
        throw std::invalid_argument("Invalid Euler buffer sizes.");

    for (std::size_t i = 0; i < state.size(); ++i)
        state[i] += dt * derivatives[i];
}
