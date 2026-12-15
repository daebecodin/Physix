#pragma once

/*
 * Implementation of Semi-Implicit Euler 
 */
#include "euler.h"
#include "integrators/integrator.h"
#include <span>
#include <vector>

namespace math
{
    class EulerCromerIntegrator : public EulerIntegrator
    {
    public:
        std::string_view name() const override { return "Euler-Cromer"; }

    private:
        /*
         *
         */
        inline StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;
    };

    inline StepResult EulerCromerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
    {
        throw std::logic_error("not implemented");
    }
}
