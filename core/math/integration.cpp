#include "integrators/euler.h"
#include "math/numerical.h"
#include "integrators/integrator.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "integrators/rk4-embedded.h"
#include "integrators/sph-leapfrog.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace math
{
    StepResult Integrator::step_split(std::span<double> state, const SplitDerivatives& evaluate, double dt) const
    {
        if (!supports_general_state())
        {
            throw std::invalid_argument("This integrator requires a different state layout for gas timesteps.");
        }

        return step(state, combine_split_derivatives(evaluate, state.size()), dt);
    }

    Integrator::ComputeDerivative Integrator::combine_split_derivatives(const SplitDerivatives& evaluate,
                                                                       std::size_t state_size)
    {
        // Unsplit methods evaluate both operators at the same stage state and add the rates.
        return [&evaluate, gravity_rates = std::vector<double>(state_size)](
            std::span<const double> trial, std::span<double> derivatives) mutable
        {
            evaluate.gravity_kick(trial, gravity_rates);
            evaluate.drift_and_hydro(trial, derivatives);
            for (std::size_t i = 0; i < derivatives.size(); ++i)
            {
                derivatives[i] += gravity_rates[i];
            }
        };
    }

    StepResult EulerIntegrator::step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const
    {
        std::vector<double> derivatives(state.size());
        evaluate(state, derivatives);

        for (std::size_t i = 0; i < state.size(); ++i)
        {
            state[i] += dt * derivatives[i];
        }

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

    StepResult SphLeapfrogIntegrator::step_split(std::span<double> state, const SplitDerivatives& evaluate,
                                                double dt) const
    {
        if (!math::positive_finite(dt) || !evaluate.gravity_kick || !evaluate.drift_and_hydro)
        {
            throw std::invalid_argument("SPH Leapfrog requires a positive finite timestep and both derivative callbacks.");
        }

        const double half_dt = 0.5 * dt;
        std::vector<double> candidate(state.begin(), state.end());
        std::vector<double> rates(state.size());
        std::vector<double> midpoint(state.size());

        // 1. Kick velocities using gravity at the starting positions. Positions and u stay fixed.
        evaluate.gravity_kick(candidate, rates);
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            candidate[i] += half_dt * rates[i];
        }

        // 2. Predict position, velocity, and energy at the midpoint using only drift and hydro.
        // Reevaluate pressure and viscosity at that trial state before advancing the full interval.
        evaluate.drift_and_hydro(candidate, rates);
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            midpoint[i] = candidate[i] + half_dt * rates[i];
        }

        evaluate.drift_and_hydro(midpoint, rates);
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            candidate[i] += dt * rates[i];
        }

        // 3. Recompute gravity at the new positions and finish the velocity kick.
        evaluate.gravity_kick(candidate, rates);
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            candidate[i] += half_dt * rates[i];
        }

        // Publish the candidate only after all four evaluations succeed.
        std::ranges::copy(candidate, state.begin());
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
