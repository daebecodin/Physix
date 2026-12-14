#pragma once

#include <vector>

class ParticleBatch;

namespace math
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
}
