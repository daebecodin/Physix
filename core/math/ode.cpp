#include "ode.h"
#include "gravity_detail.h"

#include <algorithm>
#include <array>

namespace math
{
    template <class Real>
    void ode_n_body_first_order(std::span<const Real> state, std::size_t count, Real G,
                               std::span<const Real> masses, std::span<Real> dxdt, Real softening)
    {
        const Real softeningSquared = checkedSofteningSquared(softening);
        const auto acceleration = prepareNBodyDerivatives(state, count, masses, dxdt);

        computeAccelerations(count, G, softeningSquared,
            MasslessSources::Skip,
            [&](std::size_t i)
            {
                return std::array<Real, 3>{state[3 * i], state[3 * i + 1], state[3 * i + 2]};
            },
            [&](std::size_t i) { return masses[i]; },
            [&](std::size_t i, const std::array<Real, 3>& value)
            {
                std::copy(value.begin(), value.end(), acceleration.begin() + 3 * i);
            });
    }

    template void ode_n_body_first_order<float>(
        std::span<const float>, std::size_t, float, std::span<const float>, std::span<float>, float);

    template void ode_n_body_first_order<double>(
        std::span<const double>, std::size_t, double, std::span<const double>, std::span<double>, double);
}
