/**
 * @file
 * @brief Compares embedded Runge–Kutta integrators on the Solar System preset.
 */
#include "integrators/rk4-embedded.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"
#include "demo/presets/solar_system/solar_system.h"

#include <array>
#include <vector>

int main()
{
    const auto system = Physix::Presets::SolarSystem.build({});
    const BenchmarkUntil run{
        /*
         * Start with a 0.5-day proposal. All four embedded RK schemes
         * adjust subsequent timesteps according to their error tolerances.
         * The shared end time keeps their annual comparisons equivalent.
         */
        .initial_dt = 0.5,
        .end_time = system.time() + 365.25,
    };
    constexpr std::array tolerance_levels{1e-7, 1e-9, 1e-11};

    std::vector<IntegratorBenchmarkResult> results;
    for (const double tolerance : tolerance_levels)
    {
        const math::EmbeddedRKTolerances tolerances{.atol = tolerance, .rtol = tolerance};
        const math::EmbeddedRKIntegrator rkf45{math::tab_RKF45, tolerances};
        const math::EmbeddedRKIntegrator dopri{math::tab_DOPRI54, tolerances};
        const math::EmbeddedRKIntegrator rkf78{math::tab_RKF78, tolerances};
        const math::EmbeddedRKIntegrator dverk{math::tab_DVERK65, tolerances};

        const std::array<const math::Integrator*, 4> schemes{
            &rkf45, &dopri, &rkf78, &dverk,
        };
        const auto batch = benchmark_integrators(system, schemes, run);
        results.insert(results.end(), batch.begin(), batch.end());
    }

    Physix::Plot::integrator_performance(results);
}
