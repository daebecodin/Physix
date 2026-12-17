/*
 * Compare fixed-step integrators on a supplied system.
 */
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

void run_fixed_step_comparison(const System<double>& system)
{
    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const math::RK4Integrator rk4;

    const std::array<const math::Integrator*, 3> schemes
    {
        &leapfrog, &euler, &rk4
    };

    /*
     * Sweep from fine to deliberately coarse timesteps to expose the
     * accuracy and runtime differences between Euler, Leapfrog and RK4.
     * All steps divide the 3650-unit comparison duration exactly.
     */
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
