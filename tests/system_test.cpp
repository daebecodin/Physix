/**
 * @file
 * @brief System construction, particle insertion, and position view checks.
 */

#include <iostream>
#include <cassert>
#include <cmath>

#include "integrators/rk4.h"
#include "particle.h"
#include "system.h"

using namespace std;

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
    assert(system_x[0] == p1.position[0]);
    assert(system_x[1] == p2.position[0]);
    assert(system_y[0] == p1.position[1]);
    assert(system_y[1] == p2.position[1]);
    assert(system_z[0] == p1.position[2]);
    assert(system_z[1] == p2.position[2]);
    cout << "PASSED\n";

    cout << "\nsnapshot test\n";
    const auto saved = system.snapshotPositions();
    assert(saved.x.size() == 2);
    assert(saved.y.size() == 2);
    assert(saved.z.size() == 2);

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
    assert(saved.x.size() == 2);
    assert(saved.y.size() == 2);
    assert(saved.z.size() == 2);

    assert(saved.x[0] == p1.position[0]);
    assert(saved.x[1] == p2.position[0]);
    assert(saved.y[0] == p1.position[1]);
    assert(saved.y[1] == p2.position[1]);
    assert(saved.z[0] == p1.position[2]);
    assert(saved.z[1] == p2.position[2]);

    const auto live_x = system.x();
    assert(live_x.size() == 3);
    assert(live_x[2] == p3.position[0]);

    const auto live_y = system.y();
    assert(live_y.size() == 3);
    assert(live_y[2] == p3.position[1]);

    const auto live_z = system.z();
    assert(live_z.size() == 3);
    assert(live_z[2] == p3.position[2]);

    cout << "PASSED\n";

    cout << "\nSun–Earth preset test\n";
    auto sun_earth = System<double>::build_preset(Preset::SunEarth);
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx().size() == sun_earth.size());
    assert(sun_earth.vy().size() == sun_earth.size());
    assert(sun_earth.vz().size() == sun_earth.size());
    assert(sun_earth.vx()[1] == Physix::InitialConditions::Earth.velocity[0]);
    assert(sun_earth.vy()[1] == Physix::InitialConditions::Earth.velocity[1]);
    assert(sun_earth.vz()[1] == Physix::InitialConditions::Earth.velocity[2]);
    sun_earth.step(0.1, math::RK4Integrator{});
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx()[1] != Physix::InitialConditions::Earth.velocity[0]);
    cout << "PASSED\n";

    cout << "\nSolar System preset test\n";
    auto solar_system = System<double>::build_preset(Preset::SolarSystem);
    const auto initial_positions = solar_system.snapshotPositions();
    assert(initial_positions.x.size() == 9);
    assert(initial_positions.y.size() == 9);
    assert(initial_positions.z.size() == 9);

    solar_system.step(0.1, math::RK4Integrator{});
    assert(solar_system.time() == 0.1);
    const auto updated_positions = solar_system.snapshotPositions();
    for (std::size_t i = 0; i < initial_positions.x.size(); ++i)
    {
        assert(std::isfinite(updated_positions.x[i]));
        assert(std::isfinite(updated_positions.y[i]));
        assert(std::isfinite(updated_positions.z[i]));
        assert(updated_positions.x[i] != initial_positions.x[i]);
    }
    cout << "PASSED\n";

    return 0;

}
