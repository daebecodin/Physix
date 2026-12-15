#include "integrators/euler.h"
#include "integrators/integrator.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "integrators/rk4-embedded.h"

#include <cstddef>
#include <vector>

namespace math
{
    StepResult EulerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
    {
        std::vector<double> derivatives(state.size());
        evaluate(state, derivatives);

        for (std::size_t i = 0; i < state.size(); ++i)
            state[i] += dt * derivatives[i];

        return {dt, dt};
    }

    StepResult LeapfrogIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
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

        return {dt, dt};
    }

    StepResult RK4Integrator::step(std::span<double> state, const ComputeDerivative &evaluate, double dt) const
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

        return {dt, dt};
    }

    void RK4Integrator::step_intermediate(std::span<const double> state, std::span<const double> derivative, std::span<double> trial, const double scale) const
    {
        for (std::size_t i = 0; i < trial.size(); ++i)
        {
            trial[i] = state[i] + scale * derivative[i];
        }
    }
}
