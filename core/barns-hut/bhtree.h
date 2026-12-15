#pragma once

/**
 * @file
 * @brief Barnes–Hut acceleration for an isolated 3D particle system.
 */

#include <span>

namespace math
{
    /**
     * @brief Builds an octree and evaluates gravity at every particle position.
     * @param[in] positions Packed xyz triples from a single derivative evaluation.
     * @param[in] masses One finite, nonnegative mass per position. Zero-mass
     * particles receive acceleration and contribute no source mass.
     * @param[in] G Finite, nonnegative gravitational constant in the caller's units.
     * @param[out] accelerations Packed xyz acceleration triples in input order.
     * @param[in] openingAngle Finite, nonnegative limit on cell width divided by
     * distance to its center of mass. Zero evaluates individual sources.
     * @param[in] softening Finite, nonnegative softening length in the caller's units.
     * @pre The output span does not overlap either input span.
     * @throws std::invalid_argument If sizes or inputs are invalid, or if an
     * evaluated nonzero-mass source overlaps another particle with zero softening.
     * @throws std::overflow_error If the total source mass is unrepresentable.
     */
    void computeBarnesHutAccelerations(std::span<const double> positions,
                                      std::span<const double> masses, double G,
                                      std::span<double> accelerations,
                                      double openingAngle, double softening = 0.0);
}
