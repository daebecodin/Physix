#include "gravity.h"
#include "gravity_detail.h"
#include "particle.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace math
{
    void computeAccel(const ParticleBatch& batch, double G, std::vector<double>& acceleration,
                      double softening)
    {
        const double softeningSquared = checkedSofteningSquared(softening);

        const auto masses = batch.masses();

        const auto x = batch.x();
        const auto y = batch.y();
        const auto z = batch.z();

        const auto count = batch.batchSize();
        acceleration.resize(3 * count);
        computeAccelerations(count, G, softeningSquared,
            MasslessSources::Skip,
            [&](std::size_t i) { return std::array<double, 3>{x[i], y[i], z[i]}; },
            [&](std::size_t i) { return masses[i]; },
            [&](std::size_t i, const std::array<double, 3>& value)
            {
                std::copy(value.begin(), value.end(), acceleration.begin() + 3 * i);
            });
    }
}
