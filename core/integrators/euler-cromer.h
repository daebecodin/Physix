#pragma once

/*
 * Implementation of Semi-Implicit Euler 
 */
#include "euler.h"
#include <span>
#include <vector>

class EulerCromerIntegrator : public EulerIntegrator
{
    /*
     * 
     */
    inline void step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;
};

inline void EulerCromerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
{

}
