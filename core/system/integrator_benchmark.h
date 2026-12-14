#pragma once

#include "system.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct NamedIntegrator
{
    std::string_view name;
    const math::Integrator& integrator;
};

struct IntegratorTiming
{
    std::string name;
    double milliseconds;
};

/**
 * @brief Measures median runtime for the same number of integration steps per scheme.
 * @details Copies the initial state before timing each trial. Only stepping is timed.
 * @param initial_system Initial conditions shared by every trial.
 * @param schemes Integrators and their display names.
 * @param dt Positive, finite timestep in simulation units.
 * @param steps Number of steps per trial.
 * @param trials Number of timings per scheme.
 */
inline std::vector<IntegratorTiming> benchmark_integrators(const System<double>& initial_system,
        std::span<const NamedIntegrator> schemes, double dt, std::size_t steps, std::size_t trials = 5)
{
    if (schemes.empty() || !std::isfinite(dt) || dt <= 0.0 || steps == 0 || trials == 0)
        throw std::invalid_argument("Benchmark needs schemes, a positive timestep, steps, and trials.");

    std::vector<IntegratorTiming> timings;
    timings.reserve(schemes.size());
    std::vector<double> samples(trials);

    for (const auto& scheme : schemes)
    {
        for (double& elapsed : samples)
        {
            auto system = initial_system;
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t step = 0; step < steps; ++step)
                system.step(dt, scheme.integrator);
            const auto end = std::chrono::steady_clock::now();
            elapsed = std::chrono::duration<double, std::milli>(end - start).count();
        }

        std::sort(samples.begin(), samples.end());
        const double median = std::midpoint(samples[(trials - 1) / 2], samples[trials / 2]);
        timings.push_back({std::string(scheme.name), median});
    }

    return timings;
}
