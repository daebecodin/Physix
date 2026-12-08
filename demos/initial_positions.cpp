/*
 * 
 */
#include "system.h"
#include <matplot/matplot.h>

int main() 
{
    System<double> system(0, 1.0, 1.0);

    ParticleInitialConditions p1 =
    {
        "p1",
        1.0,
        1.0,
        {1.0, 2.0, 3.0},
        {0.0, 0.0, 0.0}

    };

    ParticleInitialConditions p2 =
    {
"p2",
        1.0,
        1.0,
        {4.0, 5.0, 6.0},
        {0.0, 0.0, 0.0}
    };
    system.add(p1);
    system.add(p2);

    const auto saved = system.snapshotPositions();
    matplot::scatter(saved.x, saved.y);
    matplot::show();

    return 0;

}
