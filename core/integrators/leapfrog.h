#pragma once
/**
 * @file
 * @brief Leapfrog integration interface for packed particle states.
 */

#include "integrators/integrator.h"
#include <span>
#include <vector>

namespace math
{
    class LeapfrogIntegrator : public Integrator
    {
        public:
            std::string_view name() const override { return "Leapfrog"; }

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
            StepResult step(std::span<double> state, const ComputeDerivative& evaluated, double dt) const override;
    };
}
