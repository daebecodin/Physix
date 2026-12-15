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
            {
                throw std::invalid_argument("Center of mass is undefined for zero total mass.");
            }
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

        auto& [cx, cy, cz] = center;
        auto& [cvx, cvy, cvz] = center_velocity;


        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const double weight = masses[i] / total_mass;
            cx += weight * x[i];
            cy += weight * y[i];
            cz += weight * z[i];
            cvx += weight * vx[i];
            cvy += weight * vy[i];
            cvz += weight * vz[i];
        }

        // Measure positions and velocities in the center-of-mass frame.
        std::array<double, 3> angular_momentum {};
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            const auto specific_momentum = cross_product({x[i] - cx, y[i] - cy, z[i] - cz}, {vx[i] - cvx, vy[i] - cvy, vz[i] - cvz});

            for (std::size_t axis = 0; axis < angular_momentum.size(); ++axis)
            {
                angular_momentum[axis] += masses[i] * specific_momentum[axis];
            }
        }

        return angular_momentum;
    }
}
