#pragma once

#include "numerical.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

namespace math
{
    /**
     * @brief Controls how the gravity loop handles zero-mass sources.
     * @details A zero-mass body can receive acceleration in either mode.
     */
    enum class MasslessSources
    {
        Include, ///< Evaluate the pair and check its separation even if the source has zero mass.
        Skip     ///< Skip the pair before checking its separation if the source has zero mass.
    };

    /**
     * @brief Copies velocities into the position derivatives of a packed N-body state.
     * @return The remaining derivative span for the acceleration triples.
     * @throws std::invalid_argument If the packed buffers do not match the body count.
     */
    template <class Real>
    std::span<Real> prepareNBodyDerivatives(std::span<const Real> state, std::size_t count,
                                          std::span<const Real> masses, std::span<Real> derivatives)
    {
        if (masses.size() != count || state.size() / 6 != count || state.size() % 6 != 0 ||
            derivatives.size() != state.size())
        {
            throw std::invalid_argument("Invalid N-body buffer sizes.");
        }

        const auto velocity = state.subspan(3 * count);
        std::copy(velocity.begin(), velocity.end(), derivatives.begin());

        return derivatives.subspan(3 * count);
    }

    template <class Real>
    constexpr Real inverseSquareAcceleration(Real strength, Real distanceSquared)
    {
        return strength / distanceSquared;
    }

    template <class Real>
    Real checkedSofteningSquared(Real softening)
    {
        if (!std::isfinite(softening) || softening < Real{})
        {
            throw std::invalid_argument("Invalid gravity softening.");
        }
        return softening * softening;
    }

    template <class Real>
    constexpr std::array<Real, 3> scaledDirection(Real magnitude, Real x, Real y, Real z, Real distance)
    {
        return {magnitude * x / distance, magnitude * y / distance, magnitude * z / distance};
    }

    template <class Real>
    std::array<Real, 3> pointMassAcceleration(const std::array<Real, 3>& target,
                                              const std::array<Real, 3>& source,
                                              Real strength, Real softeningSquared)
    {
        const auto& [tx, ty, tz] = target;
        const auto& [sx, sy, sz] = source;

        const Real dx = sx - tx;
        const Real dy = sy - ty;
        const Real dz = sz - tz;

        const Real distanceSquared = squaredMagnitude(dx, dy, dz) + softeningSquared;
        if (distanceSquared == Real{})
        {
            throw std::invalid_argument("Bodies must have non-zero separations");
        }

        const Real magnitude = inverseSquareAcceleration(strength, distanceSquared);

        return scaledDirection(magnitude, dx, dy, dz, std::sqrt(distanceSquared));
    }

    template <class Real, class PositionAt, class MassAt, class Store>
    void computeAccelerations(std::size_t count, Real G, Real softeningSquared,
                              MasslessSources masslessSources,
                              PositionAt positionAt, MassAt massAt, Store store)
    {
        std::vector<std::size_t> sources;
        for (std::size_t j = 0; j < count; ++j)
        {
            if (masslessSources == MasslessSources::Include || massAt(j) != Real{})
            {
                sources.push_back(j);
            }
        }
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto target = positionAt(i);
            std::array<Real, 3> acceleration{};
            for (const auto j : sources)
            {
                if (i == j)
                {
                    continue;
                }

                const auto contribution = pointMassAcceleration(target, positionAt(j), G * massAt(j), softeningSquared);
                for (std::size_t axis = 0; axis < acceleration.size(); ++axis)
                {
                    acceleration[axis] += contribution[axis];
                }
            }
            store(i, acceleration);
        }
    }
}
