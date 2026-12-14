#pragma once

#include "system/integrator_benchmark.h"
#include "system/simulation.h"
#include <span>
#include <string_view>

namespace Physix::Plot
{
    /** @brief Labels one run in an angular momentum conservation comparison. */
    struct AngularMomentumRun
    {
        const PositionHistory& history;
        std::string_view integrator;
        double dt;
    };

    /** @brief Plots the magnitude of angular momentum against time. */
    void angular_momentum(const PositionHistory& history, bool wait = true);

    /** @brief Plots log10 relative angular momentum drift for each labeled run. */
    void angular_momentum_conservation(std::span<const AngularMomentumRun> runs, bool wait = true);

    /** @brief Plots median stepping runtime for each integrator in milliseconds. */
    void integrator_runtime(std::span<const IntegratorTiming> timings, bool wait = true);

    /** @brief Plots changes in eccentricity and period against elapsed orbital periods. */
    void eccentricity_evolution(const PositionHistory& history, bool wait = true);

    /** @brief Plot overload */
    void plot(std::span<const AngularMomentumRun> comparisons);
}
