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

    /**
     * @brief Plots median integration runtime in seconds against final relative energy error on log scales.
     * @param timings Benchmark results grouped into curves by name and ordered by measured error.
     * @param wait Whether to wait for the figure to close. ImPlot3D uses a blocking window.
     * @throws std::invalid_argument If the results are empty or contain nonpositive or nonfinite values.
     */
    void integrator_performance(std::span<const IntegratorBenchmarkResult> timings, bool wait = true);

    /** @brief Plots the same benchmark with an explicit backend. */
    void integrator_performance(std::span<const IntegratorBenchmarkResult> timings, Backend backend, bool wait = true);

    /** @brief Plots changes in eccentricity and period against elapsed orbital periods. */
    void eccentricity_evolution(const PositionHistory& history, bool wait = true);

    /** @brief Plot overload */
    void plot(std::span<const AngularMomentumRun> comparisons);
}
