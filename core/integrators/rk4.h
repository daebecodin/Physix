#pragma once
/*
 * 
 */

#include "integrators/integrator.h"
#include <span>

namespace math
{
    class RK4Integrator : public Integrator
    {
        public:
            std::string_view name() const override { return "RK4"; }

            /** @brief RK4 advances every component using the derivatives supplied by the callback. */
            bool supports_general_state() const override { return true; }

            /*
             *
             */
            StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;

            /*
             *
             */
            void step_intermediate(std::span<const double> state, std::span<const double> derivative, std::span<double> trial, const double scale) const;
    };
}
