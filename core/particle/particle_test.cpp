#include "particle.h"
#include <iostream>
#include <cassert>

using namespace std;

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

    ParticleInitialConditions p2 =
    {
        "p2",
        1.0,
        1.0,
        {1, 0, 0},
        {0, 0, 0}
    };


    cout << "adding particles" << '\n';
  
    b1.add(p1);
    b1.add(p2);

    assert(b1.batchSize() != 0);
    assert(b1.batchSize() == 2);

    cout << b1.batchSize() << '\n';

    return 0;

}






