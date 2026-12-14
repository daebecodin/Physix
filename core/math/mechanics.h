#pragma once

#include <array>

class ParticleBatch;

namespace math
{
    /** @brief Returns the total angular momentum about the center of mass. */
    std::array<double, 3> compute_angular_momentum(const ParticleBatch& batch);
}
