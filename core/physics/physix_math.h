#pragma once

/**
 * @file
 * @brief Physics calculators and the batch-based gravity interface.
 */

#include "nbody.h"
#include "orbital/orbital_calculations.h"
#include "projectile/projectile_calculations.h"

#include <vector>

class ParticleBatch;

namespace sim
{
    /**
     * @brief Computes the gravitational acceleration of each particle.
     * @param batch Particles providing positions and masses, in batch order.
     * @param G Gravitational constant in the caller's unit system.
     * @param[out] acceleration Resized to hold one xyz acceleration triple per particle.
     * @param softening Nonnegative length added in quadrature to particle separations.
     * @throws std::invalid_argument If softening is invalid or if an unsoftened
     *         nonzero-mass source overlaps another particle.
     */
    void computeAccel(const ParticleBatch& batch, double G, std::vector<double>& acceleration,
                      double softening = 0.0);
}
