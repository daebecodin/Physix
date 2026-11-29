#pragma once

#include "nbody.h"
#include "orbital/orbital_calculations.h"
#include "projectile/projectile_calculations.h"

#include <vector>

class ParticleBatch;

namespace sim
{
    // Write xyz acceleration for each particle, in batch order.
    void computeAccel(const ParticleBatch& batch, double G, std::vector<double>& acceleration,
                      double softening = 0.0);
}
