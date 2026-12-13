/**
 * @file
 * @brief Records particle positions during a simulation run.
 */
#pragma once

#include "system.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

/** @brief Stores the time and positions for each saved simulation sample. */
struct PositionHistory
{
    std::vector<double> times; ///< Simulation time of each saved sample.
    std::vector<Physix::Plot::PositionSnapshot> snapshots; ///< Positions at the matching index in times.
    std::vector<double> energies;
};

/**
 * @brief Advances a copy of the system and records its positions at regular step intervals.
 * @param system Initial system state to copy and advance.
 * @param integrator Algorithm used to advance each step.
 * @param dt Duration of one simulation step.
 * @param steps Total number of integration steps to take.
 * @param save_every Number of completed steps between saved samples.
 * @return The starting sample and the samples saved at the requested interval.
 * @throws std::invalid_argument If save_every is zero.
 */
inline PositionHistory record_position(System<double> system, const Integrator& integrator,
        double dt, std::size_t steps, std::size_t save_every)
{
    if (save_every == 0)
    {
        // A zero interval would make the remainder check invalid.
        throw std::invalid_argument("save onterval must be greater than 0");
    }

    PositionHistory history;
    /*
     * Record the starting state before taking a step. Save the time and
     * positions together so they can be read using the same index.
     */
    history.times.push_back(system.time());
    history.energies.push_back(system.total_energy());
    history.snapshots.push_back(system.snapshotPositions());

    for (std::size_t step = 0; step < steps; ++step)
    {
        system.step(dt, integrator);

        // step starts at zero. Adding one counts the steps already taken.
        if ((step + 1) % save_every == 0)
        {
            history.times.push_back(system.time());
            history.energies.push_back(system.total_energy());
            history.snapshots.push_back(system.snapshotPositions());
        }
    }

    return history;
}
