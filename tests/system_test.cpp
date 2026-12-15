/**
 * @file
 * @brief System construction, particle insertion, and position view checks.
 */

#include <iostream>
#include <cassert>
#include <cmath>

#include "integrators/euler.h"
#include "integrators/rk4-embedded.h"
#include "integrators/rk4.h"
#include "particle.h"
#include "simulation.h"
#include "system.h"

using namespace std;

/** @brief Checks that System dispatches gravity and applies the opening angle. */
static void test_gravity_solver_selection()
{
    System<double> direct(1.0, 0.0);
    for (int x = -4; x <= 4; ++x)
        direct.add({"Source", 1.0, 0.0, {static_cast<double>(x), 0.0, 0.0}, {}});

    constexpr double tracer_x = 80.0;
    direct.add({"Tracer", 0.0, 0.0, {tracer_x, 0.0, 0.0}, {}});
    assert(direct.gravity_solver() == GravitySolver::Direct);

    auto tree = direct;
    tree.set_gravity_solver(GravitySolver::BarnesHut);
    assert(tree.gravity_solver() == GravitySolver::BarnesHut);

    auto exact_tree = tree;
    exact_tree.set_barnes_hut_opening_angle(0.0);

    const math::EulerIntegrator euler;
    direct.step(1.0, euler);
    tree.step(1.0, euler);
    exact_tree.step(1.0, euler);

    // The default angle accepts the whole root cell for this distant tracer.
    constexpr double root_acceleration = -9.0 / (tracer_x * tracer_x);
    assert(std::abs(tree.vx().back() - root_acceleration) < 1e-14);
    assert(std::abs(tree.vx().back() - direct.vx().back()) > 1e-8);
    assert(std::abs(exact_tree.vx().back() - direct.vx().back()) < 1e-14);
}

/**
 * @brief Checks particle insertion, position snapshots, and the Solar System preset.
 * @return Zero when the checks complete successfully.
 */
int main()
{
    ParticleInitialConditions p1 =
    {
        "p1",
        1.0,
        1.0,
        {1.0, 2.0, 3.0},
        {0, 0, 0}
    };

    ParticleInitialConditions p2 =
    {
        "p2",
        1.0,
        1.0,
        {4.0, 5.0, 6.0},
        {0, 0, 0}
    };

    cout << "\nSystem Tests\n";

    cout << "gravity solver selection test\n";
    test_gravity_solver_selection();
    cout << "PASSED\n";

    cout << "create test\n";
    System<double> system(1.0, 0.0);
    assert(system.size() == 0);
    cout << "PASSED\n";

    cout << "\nadding test\n";
    auto sp1 = system.add(p1);
    auto sp2 = system.add(p2);
    assert(sp1.index != sp2.index);
    cout << "PASSED\n";

    cout << "\nsize test\n";
    assert(system.size() == 2);
    assert(system.x().size() == 2);
    assert(system.y().size() == 2);
    assert(system.z().size() == 2);
    cout << "PASSED\n";

    cout << "\nvalue test\n";
    const auto system_x = system.x();
    const auto system_y = system.y();
    const auto system_z = system.z();
    const auto& [p1_x, p1_y, p1_z] = p1.position;
    const auto& [p2_x, p2_y, p2_z] = p2.position;
    assert(system_x[0] == p1_x);
    assert(system_x[1] == p2_x);
    assert(system_y[0] == p1_y);
    assert(system_y[1] == p2_y);
    assert(system_z[0] == p1_z);
    assert(system_z[1] == p2_z);
    cout << "PASSED\n";

    cout << "\nsnapshot test\n";
    const auto [saved_x, saved_y, saved_z] = system.snapshotPositions();
    assert(saved_x.size() == 2);
    assert(saved_y.size() == 2);
    assert(saved_z.size() == 2);

    ParticleInitialConditions p3 =
    {
        "p3",
        1.0,
        1.0,
        {7.0, 8.0, 9.0},
        {0, 0, 0}
    };
    system.add(p3);
    assert(system.size() == 3);
    assert(saved_x.size() == 2);
    assert(saved_y.size() == 2);
    assert(saved_z.size() == 2);

    assert(saved_x[0] == p1_x);
    assert(saved_x[1] == p2_x);
    assert(saved_y[0] == p1_y);
    assert(saved_y[1] == p2_y);
    assert(saved_z[0] == p1_z);
    assert(saved_z[1] == p2_z);

    const auto& [p3_x, p3_y, p3_z] = p3.position;
    const auto live_x = system.x();
    assert(live_x.size() == 3);
    assert(live_x[2] == p3_x);

    const auto live_y = system.y();
    assert(live_y.size() == 3);
    assert(live_y[2] == p3_y);

    const auto live_z = system.z();
    assert(live_z.size() == 3);
    assert(live_z[2] == p3_z);

    cout << "PASSED\n";

    cout << "\nSun–Earth preset test\n";
    auto sun_earth = System<double>::build_preset(Preset::SunEarth);
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx().size() == sun_earth.size());
    assert(sun_earth.vy().size() == sun_earth.size());
    assert(sun_earth.vz().size() == sun_earth.size());
    const auto& [earth_vx, earth_vy, earth_vz] = Physix::InitialConditions::Earth.velocity;
    assert(sun_earth.vx()[1] == earth_vx);
    assert(sun_earth.vy()[1] == earth_vy);
    assert(sun_earth.vz()[1] == earth_vz);
    sun_earth.step(0.1, math::RK4Integrator{});
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx()[1] != earth_vx);
    cout << "PASSED\n";

    cout << "\nSolar System preset test\n";
    auto solar_system = System<double>::build_preset(Preset::SolarSystem);
    const auto [initial_x, initial_y, initial_z] = solar_system.snapshotPositions();
    assert(initial_x.size() == 9);
    assert(initial_y.size() == 9);
    assert(initial_z.size() == 9);

    solar_system.step(0.1, math::RK4Integrator{});
    assert(solar_system.time() == 0.1);
    const auto [updated_x, updated_y, updated_z] = solar_system.snapshotPositions();
    for (std::size_t i = 0; i < initial_x.size(); ++i)
    {
        assert(std::isfinite(updated_x[i]));
        assert(std::isfinite(updated_y[i]));
        assert(std::isfinite(updated_z[i]));
        assert(updated_x[i] != initial_x[i]);
    }
    cout << "PASSED\n";

    cout << "\nFixed-step recording cadence test\n";
    const auto orbit_start = System<double>::build_preset(Preset::SunEarth);
    const math::RK4Integrator rk4;
    const auto fixed_history = record_position({
        .name = "RK4",
        .system = orbit_start,
        .integrator = rk4,
        .dt = 0.25,
        .steps = 3,
        .save_every = 2,
    });
    assert(fixed_history.times.size() == 2);
    assert(fixed_history.times.front() == 0.0 && fixed_history.times.back() == 0.5);
    cout << "PASSED\n";

    cout << "\nAdaptive recording to an end time test\n";
    const math::EmbeddedRKIntegrator<7> dopri{math::tab_DOPRI54, {1e-12, 1e-12}};
    constexpr double end_time = 20.0;
    RecordParams adaptive_params{
        .name = dopri.name(),
        .system = orbit_start,
        .integrator = dopri,
        .dt = 50.0,
        .steps = 1,
        .save_every = 1,
        .end_time = end_time,
    };
    const auto adaptive_history = record_position(adaptive_params);
    assert(adaptive_history.times.size() > 3);
    assert(adaptive_history.times.front() == 0.0 && adaptive_history.times.back() == end_time);
    for (std::size_t i = 1; i < adaptive_history.times.size(); ++i)
        assert(adaptive_history.times[i] > adaptive_history.times[i - 1]);

    auto direct_orbit = orbit_start;
    const auto [dt_used, dt_next] = direct_orbit.step(end_time, dopri);
    assert(dt_used < end_time);
    assert(adaptive_history.times[1] == dt_used);
    direct_orbit.step(dt_next, dopri);
    assert(adaptive_history.times[2] == direct_orbit.time());

    adaptive_params.save_every = adaptive_history.times.size();
    const auto sparse_history = record_position(adaptive_params);
    assert(sparse_history.times.size() == 2 && sparse_history.times.back() == end_time);
    assert(orbit_start.time() == 0.0);
    cout << "PASSED\n";

    cout << "\nEnd-time rounding test\n";
    auto rounding_start = orbit_start;
    rounding_start.step(0.03, rk4);
    const auto rounding_history = record_position({
        .name = "RK4",
        .system = rounding_start,
        .integrator = rk4,
        .dt = 0.5,
        .save_every = 1,
        .end_time = 0.29,
    });
    assert(rounding_history.times.front() == 0.03);
    assert(rounding_history.times.back() == 0.29);
    cout << "PASSED\n";

    return 0;

}
