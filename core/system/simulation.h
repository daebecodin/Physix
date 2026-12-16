/**
 * @file
 * @brief Records particle positions and diagnostics during a simulation run.
 */
#pragma once

#include "system.h"
#include "math/numerical.h"
#include "orbit/types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>
#include <string_view>

/** @brief Stores positions and diagnostics indexed by saved sample. */
struct PositionHistory
{
    std::vector<double> times; ///< Simulation time of each saved sample.
    std::vector<Physix::Plot::PositionSnapshot> snapshots; ///< Positions at the matching index in times.
    std::vector<double> energies;
    std::vector<std::array<double, 3>> angular_momenta;
    std::vector<orbit::OrbitalElements> orbits; ///< Empty when no orbit is selected.
};

/** @brief Parameter container for record_position(). */
struct RecordParams
{
    const std::string_view name; ///< Name used by callers to label the run.
    const System<double>& system; ///< Initial system state to copy and advance.
    const math::Integrator& integrator; ///< Algorithm used to advance each step.
    double dt; ///< Initial timestep to propose.
    std::size_t steps = 0; ///< Accepted steps to take when no end time is set.
    std::size_t save_every; ///< Number of completed steps between saved samples.
    std::optional<orbit::OrbitPair> orbit = std::nullopt; ///< Body slots to sample for orbital elements.
    std::optional<double> end_time = std::nullopt; ///< Absolute simulation time to reach, if selected.
    const sph::Solver* sph_solver = nullptr; ///< Optional borrowed override for the configured SPH solver.
};

/**
 * @brief Advances a copy of the system and records its positions at regular step intervals.
 * @param params Initial state, stepping settings, and recording options.
 * @return The starting sample, samples at the requested step cadence, and
 *         the final sample when an end time is specified.
 * @throws std::invalid_argument If save_every is zero, the end time is invalid,
 *         or stepping toward an end time requires an invalid timestep.
 */
inline PositionHistory record_position(const RecordParams& params)
{
    const auto [name, initial_system, integrator, initial_dt, steps, save_every, orbit, end_time, sph_solver] = params;
    auto system = initial_system;
    double dt = initial_dt;

    if (save_every == 0)
    {
        // A zero interval would make the remainder check invalid.
        throw std::invalid_argument("Save interval must be greater than 0.");
    }
    if (end_time && (!std::isfinite(*end_time) || *end_time < system.time()))
    {
        throw std::invalid_argument("End time must be finite and at or after the current system time.");
    }

    PositionHistory history;
    // Save all measurements together so they share the same sample index.
    const auto save_sample = [&]
    {
        history.times.push_back(system.time());
        history.energies.push_back(system.total_energy());
        history.snapshots.push_back(system.snapshotPositions());
        history.angular_momenta.push_back(system.angular_momentum());
        if (orbit)
        {
            history.orbits.push_back(system.orbital_elements(*orbit));
        }
    };

    save_sample();

    for (std::size_t step = 0; end_time ? system.time() < *end_time : step < steps; ++step)
    {
        double proposal = dt;
        if (end_time)
        {
            if (!math::positive_finite(dt))
            {
                throw std::invalid_argument("Recording to an end time requires a finite positive timestep.");
            }

            const double time = system.time();
            proposal = std::min(dt, *end_time - time);
            // The remaining duration can round up before it is added to the clock.
            if (time + proposal > *end_time)
            {
                proposal = std::nextafter(proposal, 0.0);
            }
        }

        // Both paths record the same output. Gas runs also advance the internal energy of each gas particle.
        const auto result = sph_solver ? system.step(proposal, integrator, *sph_solver)
                                       : system.step(proposal, integrator);
        dt = result.dt_next;

        if ((step + 1) % save_every == 0 || (end_time && system.time() == *end_time))
        {
            save_sample();
        }
    }

    return history;
}
