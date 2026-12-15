#pragma once

/**
 * @file
 * @brief Initial conditions for a planar belt of circular test-particle orbits.
 */

#include "system/system.h"

#include <cstddef>
#include <cstdint>

namespace orbit
{
    /** @brief Primary and sampling parameters in one consistent unit system. */
    struct CircularBeltParams
    {
        ParticleInitialConditions primary; ///< Massive body that sets the belt's center and speed.
        double G {}; ///< Gravitational constant in the selected units.
        double inner_radius {}; ///< Minimum orbital radius measured from the primary.
        double outer_radius {}; ///< Maximum orbital radius measured from the primary.
        std::size_t tracer_count {}; ///< Number of massless particles to seed.
        std::uint32_t seed = 42; ///< Seed for reproducible orbital phases and radii.
        double C = 0.0; ///< Speed of light to store in the system, if needed.
    };

    /**
     * @brief Builds a primary and a belt of massless circular tracers in the XY plane.
     * @details Samples uniformly in annulus area and uses the primary's position and
     * velocity as the reference frame. Additional bodies can be added with System::add.
     * @param params Primary, system constants, and belt sampling parameters.
     * @return A system containing the primary first, followed by the tracers.
     * @throws std::invalid_argument If the inputs cannot define a finite circular belt.
     */
    System<double> build_circular_belt(const CircularBeltParams& params);
}
