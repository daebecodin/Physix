/**
 * @file
 * @brief Collects particle data and matching SPH measurements for a gas snapshot.
 */

#include "sph/sampling.h"

#include <cstddef>
#include <stdexcept>

namespace sph
{
    GasSnapshot sample_gas(const Solver& solver, std::span<const SphParticle> particles, double time)
    {
        GasSnapshot snapshot{.time = time, .particles = {}};
        if (particles.empty())
        {
            return snapshot;
        }

        // Evaluate the solver at these exact coordinates so the gas fields match the frame.
        const auto evaluation = solver.evaluate(particles);
        if (evaluation.particles.size() != particles.size())
        {
            throw std::logic_error("SPH solver must return one result per gas particle.");
        }

        snapshot.particles.reserve(particles.size());
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            const auto& properties = evaluation.particles[i];
            snapshot.particles.push_back({.particle = particles[i],
                                          .density = properties.density,
                                          .pressure = properties.pressure,
                                          .smoothing_length = properties.smoothing_length});
        }

        return snapshot;
    }
}
