/*
 * 
 */

#include "demo/presets/body_presets.h"
#include "demo/presets/solitary/solitary_preset.h"

namespace Physix::Solitary
{
    System<double> build_solitary_system()
    {

        const ParticleInitialConditions body {"body", 600, 15, {0, 0, 0}, {0, 0, 0}};

        return System<double>::Builder(1.0, 0)
            .add(body)
            .build();
    }
}
