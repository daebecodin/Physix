/**
 * @file
 * @brief Compares fixed-step and adaptive integrators over a shared Sun–Earth interval.
 */
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "integrators/rk4-embedded.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"

#include <array>

int main()
{
    const auto system = System<double>::build_preset(Preset::SunEarth);
    const BenchmarkUntil run{
        .initial_dt = 0.5,
        .end_time = system.time() + 20.0,
    };
    constexpr math::EmbeddedRKTolerances tolerances{1e-12, 1e-12};

    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const math::RK4Integrator rk4;
    const math::EmbeddedRKIntegrator rkf45{math::tab_RKF45, tolerances};
    const math::EmbeddedRKIntegrator dopri{math::tab_DOPRI54, tolerances};
    const math::EmbeddedRKIntegrator rkf78{math::tab_RKF78, tolerances};
    const math::EmbeddedRKIntegrator dverk{math::tab_DVERK65, tolerances};

    const std::array<const math::Integrator*, 7> schemes{
        &euler, &leapfrog, &rk4, &rkf45, &dopri, &rkf78, &dverk,
    };
    const auto results = benchmark_integrators(system, schemes, run);
    Physix::Plot::integrator_performance(results);
}
