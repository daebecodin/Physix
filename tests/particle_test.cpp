/**
 * @file
 * @brief Particle batch construction and insertion checks.
 */

#include "particle.h"
#include <iostream>
#include <cassert>

using namespace std;

/**
 * @brief Exercises batch creation, particle insertion, and ID assignment.
 * @return Zero when the checks complete successfully.
 */
int main() 
{
    cout << "initializing batch" << '\n';

    ParticleBatch b1 {"batch 1"};
    b1.batchSize();

    assert(b1.batchSize() == 0);
    cout << b1.batchSize() << '\n';

    ParticleInitialConditions p1 =
    {
        "p1",
        1.0,
        1.0,
        {0, 0, 0},
        {0, 0, 0}
    };
    ParticleId id1 = b1.add(p1);

    ParticleInitialConditions p2 =
    {
        "p2",
        2.0,
        1.0,
        {1, 0, 0},
        {0, 0, 0}
    };
    ParticleId id2 = b1.add(p2);

    cout << "adding particles" << '\n';
  
    assert(b1.batchSize() != 0);
    assert(b1.batchSize() == 2);

    cout << b1.batchSize() << '\n';

    cout << "particle ids" << '\n';
    assert(id1.index == 0);
    assert(id2.index == 1);

    cout << id1.index << '\n' << id2.index << '\n';

    cout << "test diffrent particles\n\n";

    cout << "masses\n";
    assert(p1.mass != p2.mass);
    cout << p1.mass << '\n' << p2.mass << '\n';

    cout << "positions\n";
    assert(p1.position != p2.position);
    print(p1.position);
    print(p2.position);

    cout << "velocities\n";
    print(p1.velocity);
    print(p2.velocity);

    // finish tests

    return 0;

}






