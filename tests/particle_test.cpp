/**
 * @file
 * @brief Particle batch construction and insertion checks.
 */

#include <iostream>
#include <cassert>
#include <stdexcept>

#include "particle.h"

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
        {1.0, 2.0, 3.0},
        {0, 0, 0}
    };
    ParticleId id1 = b1.add(p1);
    assert(b1.batchSize() == 1);

    ParticleInitialConditions p2 =
    {
        "p2",
        1.0,
        1.0,
        {4.0, 5.0, 6.0},
        {0, 0, 0}
    };
    ParticleId id2 = b1.add(p2);
    assert(b1.batchSize() == 2);

    ParticleInitialConditions p3 =
    {
        "p3",
        1.0,
        1.0,
        {2.0, 0, 0},
        {0, 0, 0}
    };
    ParticleId id3 = b1.add(p3);
    assert(b1.batchSize() == 3);

    cout << b1.batchSize() << '\n';

    cout << "particle ids" << '\n';
    assert(id1.index == 0);
    assert(id2.index == 1);
    assert(id3.index == 2);

    cout << id1.index << '\n' << id2.index << '\n' << id3.index << '\n';

    cout << "masses\n";
    // TODO: assert mass values
    cout << p1.mass << '\n' << p2.mass << '\n' << p3.mass << '\n';

    cout << '\n' << "position tests\n";
    assert(p1.position != p2.position);
    assert(p1.position != p3.position);
    assert(p3.position != p2.position);
    cout << "PASSED\n";

    cout << '\n' << "velocity tests\n";
    assert(b1.velocity(id1) == p1.velocity);
    assert(b1.velocity(id2) == p2.velocity);
    assert(b1.velocity(id3) == p3.velocity);
    cout << "PASSED\n";

    cout << '\n' << "id testing\n";
    assert(b1.position(id1) == p1.position);
    assert(b1.position(id2) == p2.position);
    assert(b1.position(id3) == p3.position);

    // make function
    bool threw = false;
    try 
    {
        b1.position(ParticleId{9999});
    }
    catch (const std::out_of_range&)
    {
        threw = true;
    }
    assert(threw);
    cout << "PASSED\n";

    return 0;

}






