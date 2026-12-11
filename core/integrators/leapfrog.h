#pragma once
/**
 * @file
 * @brief Leapfrog integration interface for packed particle states.
 */

#include "integrators/integrator.h"
#include <span>
#include <vector>

class LeapfrogIntegrator : public Integrator
{
    public: 
        /**
         * @brief Entry point for one kick-drift-kick Leapfrog step.
         * @details Evaluates gravity at the starting positions
         * and again at the positions reached after the drift.
         *
         * @param[in,out] state Packed XYZ positions followed by XYZ velocities.
         *      - 2 body storage ex: [x0 y0 z0 x1 y1 z1 | vx0 vy0 vz0 vx1 vy1 vz1]
         *
         * @param[in] evaluated Callback that fills the derivative buffer for a supplied state.
         * @param[in] dt Duration of the step.
         */
        inline void step(std::span<double> state, const ComputeDerivative& evaluated, double dt) const override;
};

inline void LeapfrogIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
{
    std::vector<double> derivatives(state.size());
    evaluate(state, derivatives);

    /*
     * the packed state stores all XYZ position, followed by all XYZ velocities
     * The first half holds the position components and the other half holds the velocity components
     *
     * The half also represents where velocity components start in the buffer
     *
     * For component[i] uses state[i] for position and state[half + i] for velocity
     */
    const std::size_t half = state.size() / 2;

    /*
     * Kick
     *
     * update to velocity using the initial acceleration state
     */
    for (std::size_t i = 0; i < half; ++i)
    {
        state[half + i] += derivatives[half + i] * 0.5 * dt;
    }

    /*
     * Drift
     *
     * Advance positions using half-kicked velocities
     */
    for (std::size_t i = 0; i < half; ++i)
    {
        state[i] += state[half + i] * dt;
    }
    evaluate(state, derivatives);

    /*
     * Kick
     *
     * update to velocity using the recomputed acceleration state
     */
    for (std::size_t i = 0; i < half; ++i)
    {
        state[half + i] += derivatives[half + i] * 0.5 * dt;
    }



}


