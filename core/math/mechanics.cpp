#include "mechanics.h"
#include "numerical.h"
#include "particle.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>

namespace math
{
    std::array<double, 3> compute_angular_momentum(const ParticleBatch& batch)
    {
        const auto masses = batch.masses();
        const double total_mass = std::accumulate(masses.begin(), masses.end(), 0.0);
        if (total_mass == 0.0)
        {
            if (std::any_of(masses.begin(), masses.end(), [](double mass) { return mass != 0.0; }))
                throw std::invalid_argument("Center of mass is undefined for zero total mass.");
            return {};
        }

        const auto x = batch.x();
        const auto y = batch.y();
        const auto z = batch.z();
        const auto vx = batch.vx();
        const auto vy = batch.vy();
        const auto vz = batch.vz();
        std::array<double, 3> center {};
        std::array<double, 3> center_velocity {};

        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const double weight = masses[i] / total_mass;
            center[0] += weight * x[i];
            center[1] += weight * y[i];
            center[2] += weight * z[i];
            center_velocity[0] += weight * vx[i];
            center_velocity[1] += weight * vy[i];
            center_velocity[2] += weight * vz[i];
        }

        // Measure positions and velocities in the center-of-mass frame.
        std::array<double, 3> angular_momentum {};
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const auto specific_momentum = cross_product(
                {x[i] - center[0], y[i] - center[1], z[i] - center[2]},
                {vx[i] - center_velocity[0], vy[i] - center_velocity[1], vz[i] - center_velocity[2]});
            for (std::size_t axis = 0; axis < angular_momentum.size(); ++axis)
                angular_momentum[axis] += masses[i] * specific_momentum[axis];
        }

        return angular_momentum;
    }
}
