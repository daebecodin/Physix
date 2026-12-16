#pragma once

#include "system.h"
#include "math/energy.h"
#include "math/numerical.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

struct IntegratorBenchmarkResult
{
    std::string name;
    double milliseconds;
    double final_relative_energy_error = 0.0;
    double dt; ///< Fixed timestep or initial adaptive proposal.
};

struct BenchmarkUntil
{
    double initial_dt;
    double end_time;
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

namespace integrator_benchmark_detail
{
    template <typename Advance>
    std::vector<IntegratorBenchmarkResult> measure_runs(
            const System<double>& initial_system,
            std::span<const math::Integrator* const> schemes,
            double initial_dt, std::size_t trials, const Advance& advance)
    {
        if (std::find(schemes.begin(), schemes.end(), nullptr) != schemes.end())
        {
            throw std::invalid_argument("Benchmark needs non-null integrator pointers.");
        }

        const double E0 = initial_system.total_energy();
        if (!std::isfinite(E0) || E0 == 0.0)
        {
            throw std::invalid_argument("Initial energy must be finite and nonzero.");
        }

        std::vector<IntegratorBenchmarkResult> results;
        results.reserve(schemes.size());
        std::vector<double> samples(trials);

        for (const auto* scheme : schemes)
        {
            const auto& integrator = *scheme;
            double final_relative_energy{};
            for (double& elapsed : samples)
            {
                auto system = initial_system;
                elapsed = MeasureMilliseconds([&] {
                    advance(system, integrator);
                });

                const double Ef = system.total_energy();
                final_relative_energy = math::compute_relative_evergy_error(Ef, E0);
            }

            math::sort_samples(samples);
            const double median = math::median_of_sorted_samples(samples);
            results.push_back({std::string(integrator.name()), median, final_relative_energy, initial_dt});
        }

        return results;
    }
}

/**
 * @brief Measures median runtime and final relative energy error per integrator.
 * @details Copies the initial state before timing each trial. Only stepping is timed.
 * @param initial_system Initial conditions shared by every trial.
 * @param schemes Non-null pointers to integrators that remain alive throughout the call.
 * @param dt Positive, finite timestep in simulation units.
 * @param steps Number of steps per trial.
 * @param trials Number of timings per scheme.
 */
inline std::vector<IntegratorBenchmarkResult> benchmark_integrators(
        const System<double>& initial_system,
        std::span<const math::Integrator* const> schemes,
        double dt,
        std::size_t steps,
        std::size_t trials = 5)
{
    if (schemes.empty() || !math::positive_finite(dt) || steps == 0 || trials == 0)
    {
        throw std::invalid_argument("Benchmark needs schemes, a positive timestep, steps, and trials.");
    }

    return integrator_benchmark_detail::measure_runs(initial_system, schemes, dt, trials,
        [dt, steps](System<double>& system, const math::Integrator& integrator)
        {
            for (std::size_t step = 0; step < steps; ++step)
            {
                system.step(dt, integrator);
            }
        });
}

/**
 * @brief Benchmarks each integrator over the same interval of simulation time.
 * @param initial_system Starting state shared by all trials.
 * @param schemes Non-null pointers to integrators that remain alive throughout the call.
 * @param until Initial timestep proposal and absolute end time.
 * @param trials Number of timings per integrator.
 * @return Median stepping time and final relative energy error per integrator.
 */
inline std::vector<IntegratorBenchmarkResult> benchmark_integrators(
        const System<double>& initial_system,
        std::span<const math::Integrator* const> schemes,
        BenchmarkUntil until,
        std::size_t trials = 5)
{
    const auto [initial_dt, end_time] = until;
    if (schemes.empty() || trials == 0 ||
        !math::positive_finite(initial_dt) ||
        !std::isfinite(end_time) || end_time <= initial_system.time())
    {
        throw std::invalid_argument("Benchmark needs schemes, trials, a positive initial timestep, and a later end time.");
    }

    return integrator_benchmark_detail::measure_runs(initial_system, schemes, initial_dt, trials,
        [initial_dt, end_time](System<double>& system, const math::Integrator& integrator)
        {
            double dt = initial_dt;
            while (system.time() < end_time)
            {
                if (!math::positive_finite(dt))
                {
                    throw std::runtime_error("Integrator proposed an invalid timestep.");
                }

                const double time = system.time();
                double proposal = std::min(dt, end_time - time);
                // The remaining duration can round up before it is added to the clock.
                if (time + proposal > end_time)
                {
                    proposal = std::nextafter(proposal, 0.0);
                }

                dt = system.step(proposal, integrator).dt_next;
                if (system.time() <= time || system.time() > end_time)
                {
                    throw std::runtime_error("Integrator advanced outside the requested time interval.");
                }
            }
        });
}
