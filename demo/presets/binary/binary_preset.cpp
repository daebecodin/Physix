/*
 * 
 */

#include "system.h"
#include <array>
namespace Physix::Binary
{
    System<double> build_binary_system()
    {
        const auto bodies = []
        {
        const double speed = std::sqrt(600.0 / 480.0);
        const ParticleInitialConditions primary {"Primary", 600, 15, {-120, 0, 0}, {0, -speed, 0}};
        const ParticleInitialConditions secondary {"Secondary", 600, 15, {120, 0, 0}, {0, speed, 0}};

        return std::array {primary, secondary};
        }();

        System<double>::Builder builder(1.0, 0.0);
        builder.gravity_softening(0.35);

        for (const auto& body : bodies)
        {
            builder.add(body);
        }

        auto system = builder.build();
        system.set_barnes_hut_opening_angle(0.4);

        return system;
    }
}
