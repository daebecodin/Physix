#pragma once

/*
 * Implementation of Semi-Implicit Euler 
 */
#include "euler.h"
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
        inline void step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;
    };

    inline void EulerCromerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
    {

    }
}
