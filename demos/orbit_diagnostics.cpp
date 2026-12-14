/*
 * Compare fixed-step integrators on the Sun–Earth preset.
 */
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"
#include "plot/diagnostics.h"
#include "system/integrator_benchmark.h"
#include "system/simulation.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

int main()
{
    const auto system = System<double>::build_preset(Preset::SunEarth);
    const orbit::OrbitPair sun_earth{0, 1};

    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const math::RK4Integrator rk4;

    const std::array schemes
    {
        NamedIntegrator{"Leapfrog", leapfrog},
        NamedIntegrator{"Forward Euler", euler},
        NamedIntegrator{"RK4", rk4}
    };
    constexpr std::array timesteps{0.1, 0.5};
    constexpr double duration_days = 3650.0;
    constexpr double sample_days = 1.0;

    // Reserve storage so the comparisons can keep references to the histories.
    const auto run_count = schemes.size() * timesteps.size();
    std::vector<PositionHistory> histories;
    std::vector<Physix::Plot::AngularMomentumRun> comparisons;
    histories.reserve(run_count);
    comparisons.reserve(run_count);

    for (const auto& scheme : schemes)
    {
        for (const auto dt : timesteps)
        {
            // Each run covers the same duration and saves once per simulated day.
            const auto steps = static_cast<std::size_t>(std::lround(duration_days / dt));
            const auto save_every = static_cast<std::size_t>(std::lround(sample_days / dt));
            const RecordParams params
            {
                .name = scheme.name,
                .system = system,
                .integrator = scheme.integrator,
                .dt = dt,
                .steps = steps,
                .save_every = save_every,
                .orbit = sun_earth
            };
            histories.push_back(record_position(params));
            comparisons.push_back({histories.back(), scheme.name, dt});
        }
    }

    // Use the first run for the figures that show a single orbit history.
    const auto& reference = comparisons.front();
    std::cout << "Single-run plots use " << reference.integrator
              << " with a timestep of " << reference.dt << " days.\n";

    Physix::Plot::angular_momentum(reference.history, false);
    Physix::Plot::angular_momentum_conservation(comparisons, false);
    Physix::Plot::eccentricity_evolution(reference.history, false);

    std::cout << "Press Enter to close the plots.\n";
    std::cin.get();
}
