#include "energy.h"
#include "gravity_detail.h"
#include "numerical.h"
#include "particle.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace math
{
    /*
     * @brief Total energy is the sum of kinetic and signed potential energy
     *
     * @param batch System particles
     * @param G Gravitational constant
     * @param softening Plummer softening length
     */
    double compute_total_energy(const ParticleBatch& batch, double G, double softening)
    {
        const double softening_squared = checkedSofteningSquared(softening);
        double kinetic_energy {};
        double potential_energy {};
        const auto masses = batch.masses();

        auto x = batch.x();
        auto y = batch.y();
        auto z = batch.z();

        auto vx = batch.vx();
        auto vy = batch.vy();
        auto vz = batch.vz();

        std::vector<std::size_t> massive;
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            if (masses[i] == 0.0)
            {
                continue;
            }
            kinetic_energy += 0.5 * masses[i] * squaredMagnitude(vx[i], vy[i], vz[i]);
            massive.push_back(i);
        }

        for (std::size_t first = 0; first < massive.size(); ++first)
        {
            const auto i = massive[first];
            for (std::size_t second = first + 1; second < massive.size(); ++second)
            {
                const auto j = massive[second];
                auto x_diff = x[j] - x[i];
                auto y_diff = y[j] - y[i];
                auto z_diff = z[j] - z[i];

                auto r = std::sqrt(squaredMagnitude(x_diff, y_diff, z_diff) + softening_squared);
                potential_energy -= G * masses[i] * masses[j] / r;
            }
        }

        double energy {kinetic_energy + potential_energy};

        return energy;
    }

    /*
     * @brief compute relative energy error
     */
    double compute_relative_evergy_error(const double total_energy, const double initial_energy)
    {
        if (initial_energy == 0)
        {
            throw std::invalid_argument("initial energy cannot be 0");
        }

        double relative_energy
        {
            std::abs((total_energy - initial_energy) / initial_energy)
        };

        return relative_energy;
    }
}
