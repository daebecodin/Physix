#pragma once

#include "integrators/integrator.h"
#include "math/numerical.h"

#include <algorithm>
#include <chrono>
#include <limits>

namespace Physix
{
    /** @brief Controls how a live simulation spends its frame time. */
    struct SimulationStepOptions
    {
        double dt; ///< Fixed timestep or initial adaptive proposal in simulation units.
        double speed = 1.0; ///< Simulation time units earned per wall second.
        bool adaptive = false; ///< Use the integrator's next timestep proposal when available.
        double max_dt = std::numeric_limits<double>::infinity(); ///< Upper bound on a step proposal.
    };

    /** @brief Retains unused simulation time and timestep information between frames. */
    struct SimulationStepper
    {
        double credit {}; ///< Unused simulation time accumulated from frame updates.
        double next_dt {}; ///< Adaptive proposal. Clear when changing the integrator or force settings.
        double accepted_dt {}; ///< Simulation time used by the most recent accepted step.

        /**
         * @brief Advances one frame using the accumulated simulation time.
         * @details Caps the backlog and checks the frame budget between steps. Each
         *          step spends the accepted timestep, which can be smaller than the proposal.
         * @param wall_seconds Wall time elapsed since the previous frame.
         * @param options Playback speed and timestep settings for this frame.
         * @param step Callable that advances the system by one step and returns its math::StepResult.
         */
        template <class Step>
        void advance(double wall_seconds, const SimulationStepOptions& options, Step&& step)
        {
            const double initial_step = std::min(options.dt, options.max_dt);
            if (!math::positive_finite(initial_step, options.speed) || !math::nonnegative_finite(wall_seconds))
            {
                credit = 0.0;
                return;
            }

            const double suggested_step = options.adaptive && next_dt > 0.0 ? next_dt : initial_step;
            const double backlog_limit = 24.0 * std::max(initial_step, suggested_step);
            credit = std::min(credit + wall_seconds * options.speed, backlog_limit);

            using Clock = std::chrono::steady_clock;
            const auto deadline = Clock::now() + std::chrono::milliseconds(8);
            for (int step_index = 0; step_index < 32; ++step_index)
            {
                const double suggested = options.adaptive && next_dt > 0.0 ? next_dt : initial_step;
                const double bounded = std::min(suggested, options.max_dt);
                const double minimum_credit = options.adaptive ? std::min(initial_step, bounded) : bounded;
                if (credit < minimum_credit || Clock::now() >= deadline)
                {
                    break;
                }

                const double proposal = options.adaptive ? std::min(bounded, credit) : bounded;
                const math::StepResult result = step(proposal);
                accepted_dt = result.dt_used;
                next_dt = result.dt_next;
                credit -= accepted_dt;
            }
        }
    };
}
