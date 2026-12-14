#pragma once

#include <cstddef>
#include <optional>

namespace orbit
{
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
}
