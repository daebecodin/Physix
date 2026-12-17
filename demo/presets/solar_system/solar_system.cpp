/*
 * 
 */
#include "demo/presets/body_presets.h"
#include "system.h"
#include "demo/presets/solar_system/solar_system.h"

namespace Physix::SolarSystem
{

    System<double> build_solar_system()
    {

        // i want this function to create its own variables
        constexpr double gravity = InitialConditions::G;
        constexpr double light_speed = InitialConditions::C;
               
        System<double>::Builder builder(gravity, light_speed);

        // i want this loop to loop through function owned bodies
        for (const auto& body : InitialConditions::SolarSystem)
        {
            builder.add(body);
        }

        auto system = builder.build();
        return system;
    }
}
