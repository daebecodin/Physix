/*
 * Compare fixed-step integrators on the Sun–Earth preset.
 */
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <vector>

int main()
{
    const auto system = System<double>::build_preset(Preset::SunEarth);

    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const math::RK4Integrator rk4;

    const std::array<std::reference_wrapper<const math::Integrator>, 3> schemes
    {
        leapfrog, euler, rk4
    };

    constexpr std::array timesteps{0.025, 0.05, 0.1, 0.2, 0.4, 0.5,
                                   1.0, 2.0, 2.5, 5.0, 10.0, 12.5};
    constexpr std::size_t duration_days = 3650.0;

    std::vector<IntegratorBenchmarkResult> results;

    for (const double dt : timesteps)
    {
        const std::size_t steps = std::lround(duration_days / dt);
        const auto batch = benchmark_integrators(system, schemes, dt, steps);
        results.insert(results.end(), batch.begin(), batch.end());
    }

    Physix::Plot::integrator_performance(results);
}
