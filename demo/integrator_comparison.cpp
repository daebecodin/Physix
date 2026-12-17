/**
 * @file
 * @brief Compares fixed-step and adaptive integrators on a supplied system.
 */
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "integrators/rk4-embedded.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"

#include <array>

void run_integrator_comparison(const System<double>& system)
{
    const BenchmarkUntil run{
        /*
         * Use a common initial proposal of 0.5 in the supplied system's
         * time units. Fixed-step schemes retain this step and adaptive
         * schemes adjust it according to their tolerances. The appropriate
         * proposal depends on the supplied system's orbital timescales.
         */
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
