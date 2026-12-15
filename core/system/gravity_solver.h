#pragma once

/**
 * @file
 * @brief Gravity selection for N-body system steps.
 */

#include <span>

/** @brief Selects how a system computes gravitational acceleration. */
enum class GravitySolver
{
    Direct,    ///< Sum the contributions of individual sources.
    BarnesHut ///< Approximate distant groups of sources using a 3D octree.
};

namespace math
{
    /**
     * @brief Evaluates the N-body derivatives with the selected gravity solver.
     * @param solver Algorithm used to compute the accelerations.
     * @param[in] state Packed xyz position triples followed by xyz velocity triples.
     * @param[in] masses One mass per particle in state order.
     * @param G Gravitational constant in the system's units.
     * @param[out] derivatives Velocity triples followed by acceleration triples.
     * @param opening_angle Barnes–Hut acceptance threshold for cell width divided by
     * distance to its center of mass. Zero evaluates individual sources.
     * @param softening Plummer softening length. Zero recovers Newtonian point gravity.
     * @throws std::invalid_argument If the solver or its inputs are invalid.
     */
    void evaluate_gravity_derivatives(GravitySolver solver, std::span<const double> state,
                                      std::span<const double> masses, double G,
                                      std::span<double> derivatives, double opening_angle, double softening = 0.0);
}
