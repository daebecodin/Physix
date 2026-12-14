/**
 * @file
 * @brief Records particle positions and diagnostics during a simulation run.
 */
#pragma once

#include "system.h"
#include "orbit/types.h"

#include <array>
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

/**
 * @brief Parameter container for `record_position`
 * @param system Initial system state to copy and advance.
 * @param integrator Algorithm used to advance each step.
 * @param dt Duration of one simulation step.
 * @param steps Total number of integration steps to take.
 * @param save_every Number of completed steps between saved samples.
 * @param orbit Body slots to sample for eccentricity and period, if selected. 
 **/
struct RecordParams
{
    const std::string_view name;
    const System<double>& system;
    const math::Integrator& integrator;
    double dt;
    std::size_t steps;
    std::size_t save_every;
    std::optional<orbit::OrbitPair> orbit = std::nullopt;

};

/**
 * @brief Advances a copy of the system and records its positions at regular step intervals.
 * @return The starting sample and the samples saved at the requested interval.
 * @throws std::invalid_argument If save_every is zero.
 */
inline PositionHistory record_position(const RecordParams& params)
{
    auto system = params.system;
    const auto& integrator = params.integrator;
    double dt = params.dt;
    std::size_t steps = params.steps;
    std::size_t save_every = params.save_every;
    auto orbit = params.orbit;

    if (save_every == 0)
    {
        // A zero interval would make the remainder check invalid.
        throw std::invalid_argument("save onterval must be greater than 0");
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
            history.orbits.push_back(system.orbital_elements(*orbit));
    };

    save_sample();

    for (std::size_t step = 0; step < steps; ++step)
    {
        system.step(dt, integrator);

        // step starts at zero. Adding one counts the steps already taken.
        if ((step + 1) % save_every == 0)
            save_sample();
    }

    return history;
}
