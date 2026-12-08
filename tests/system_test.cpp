/**
 * @file
 * @brief System construction, particle insertion, and position view checks.
 */

#include <iostream>
#include <cassert>

#include "particle.h"
#include "system.h"

using namespace std;

/**
 * @brief Adds two particles to a System and checks their coordinates.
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
    System<double> system(0, 1.0, 0.0);
    cout << "PASSED\n";

    cout << "\nadding test\n";
    auto sp1 = system.add(p1);
    auto sp2 = system.add(p2);
    assert(sp1.index != sp2.index);
    cout << "PASSED\n";

    cout << "\nsize test\n";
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
    auto sp3 = system.add(p3);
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


    return 0;

}
