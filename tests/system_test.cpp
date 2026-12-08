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

    return 0;

}
