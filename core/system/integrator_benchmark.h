#pragma once

#include "system.h"
#include "math/energy.h"
#include "math/numerical.h"
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

struct IntegratorBenchmarkResult
{
    std::string name;
    double milliseconds;
    double final_relative_energy_error = 0.0;
    double dt;
};

/*
 * 
 */
template <typename Step>
double MeasureMilliseconds(Step&& step) {
    const auto start = std::chrono::steady_clock::now();
    step();
    const auto end = std::chrono::steady_clock::now();

    return std::chrono::duration<double, std::milli>(end - start).count();
}

/**
 * @brief Measures median runtime and final relative energy error per integrator.
 * @details Copies the initial state before timing each trial. Only stepping is timed.
 * @param initial_system Initial conditions shared by every trial.
 * @param schemes References to the integrators to benchmark.
 * @param dt Positive, finite timestep in simulation units.
 * @param steps Number of steps per trial.
 * @param trials Number of timings per scheme.
 */
inline std::vector<IntegratorBenchmarkResult> benchmark_integrators(
        const System<double>& initial_system,
        std::span<const std::reference_wrapper<const math::Integrator>> schemes,
        double dt, 
        std::size_t steps, 
        std::size_t trials = 5)
{
    if (schemes.empty() || !std::isfinite(dt) || dt <= 0.0 || steps == 0 || trials == 0)
        throw std::invalid_argument("Benchmark needs schemes, a positive timestep, steps, and trials.");

    std::vector<IntegratorBenchmarkResult> results;
    results.reserve(schemes.size());

    std::vector<double> samples(trials);

    const double E0 = initial_system.total_energy();

    if (E0 == 0 || !(std::isfinite(E0)))
    {
        throw std::invalid_argument("Initial energy must be finite and nonzero.");
    }

    for (const math::Integrator& integrator : schemes)
    {
        double final_relative_energy{};
        for (double& elapsed : samples)
        {
            auto system = initial_system;

            elapsed = MeasureMilliseconds([&]() {
                for (std::size_t step = 0; step < steps; ++step)
                {
                    system.step(dt, integrator);
                }
            });

            const double Ef = system.total_energy();
            final_relative_energy = math::compute_relative_evergy_error(Ef, E0);
        }

        math::sort_samples(samples);
        const double median = math::median_of_sorted_samples(samples);
        results.push_back({std::string(integrator.name()), median, final_relative_energy, dt});
    }

    return results;
}
