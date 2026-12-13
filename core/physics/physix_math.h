#pragma once

/**
 * @file
 * @brief Physics calculators and the batch-based gravity interface.
 */

#include "nbody.h"
#include "orbital/orbital_calculations.h"
#include "projectile/projectile_calculations.h"

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

class ParticleBatch;

namespace sim
{
    /**
     * @brief Computes the net gravitational acceleration of each particle in a batch.
     * @details Reads the position and mass spans by storage slot. For each target,
     * sums the acceleration from the other particles with nonzero mass.
     * @param[in] batch Batch that supplies the read-only position and mass spans.
     * @param[in] G Gravitational constant in the batch's unit system.
     * @param[out] acceleration Resized to three values per particle. Each slot's result
     * is stored as ax, ay, and az, in batch order.
     * @param[in] softening Finite, nonnegative length whose square is added to the
     * squared distance between particles. Defaults to zero.
     * @throws std::invalid_argument If softening is negative or nonfinite, or if an
     * evaluated pair has zero squared separation after adding softening.
     */
    void computeAccel(const ParticleBatch& batch, double G, std::vector<double>& acceleration,
            double softening = 0.0);


    /*
     * @brief Compute the total energy of a system
     * Total energy is the difference of kinetic (KE) and potential (PE)
     */
    double compute_total_energy(const ParticleBatch& batch, double steps);

    /** @brief Body slots in the particle batch for a relative orbit. */
    struct OrbitPair
    {
        std::size_t primary;
        std::size_t secondary;
    };

    /** @brief Instantaneous two-body estimates from the relative state. */
    struct OrbitalElements
    {
        double eccentricity;
        std::optional<double> period; ///< Present for a bound orbit, in simulation time units.
    };

    /** @brief Returns the total angular momentum about the center of mass. */
    std::array<double, 3> compute_angular_momentum(const ParticleBatch& batch);

    /** @brief Estimates eccentricity and period for the selected pair. */
    OrbitalElements compute_orbital_elements(const ParticleBatch& batch, double G, OrbitPair pair);
}

