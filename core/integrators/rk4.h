/*
 * 
 */

#include "integrators/integrator.h"
#include <span>
#include <vector>

class RK4Integrator : public Integrator
{
    public:
        /*
         * 
         */
        inline void step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override;

        /*
         * 
         */
        inline void step_intermediate(std::span<const double> state, std::span<const double> derivative, std::span<double> trial, const double scale) const;
};

inline void RK4Integrator::step(std::span<double> state, const ComputeDerivative &evaluate, double dt) const
{

    std::vector<double> trial_v(state.size());
    const double scale {dt};
    const double scale_half {dt / 2};

    std::vector<double> k1(state.size());
    evaluate(state, k1);
    step_intermediate(state, k1, trial_v, scale_half);
   
    std::vector<double> k2(state.size());
    evaluate(trial_v, k2);
    step_intermediate(state, k2, trial_v, scale_half);

    std::vector<double> k3(state.size());
    evaluate(trial_v, k3);
    step_intermediate(state, k3, trial_v, scale);

    std::vector<double> k4(state.size());
    evaluate(trial_v, k4);

    /*
     * 
     */
    for (std::size_t i = 0; i < state.size(); ++i)
    {
        state[i] += (dt / 6) * (k1[i] + 2*k2[i] + 2*k3[i] + k4[i]);
    }
}

inline void RK4Integrator::step_intermediate(std::span<const double> state, std::span<const double> derivative, std::span<double> trial, const double scale) const
{
    for (std::size_t i = 0; i < trial.size(); ++i)
    {
        trial[i] = state[i] + scale * derivative[i];
    }
}
