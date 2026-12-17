/*
 * 
 */

#include "demo/presets/preset.h"
#include "demo/presets/catalog.h"
#include "system.h"

namespace Physix::Binary
{
    System<double> build_binary_system();
    /*
     * The binary's orbital period is about 674 model time units. Over 680
     * units, Leapfrog at 0.4 differed from RK4 at 0.01 by about 0.003% of
     * the orbital radius, while taking 40 times fewer steps. Euler requires
     * a much smaller timestep for comparable orbital accuracy.
     */
    inline constexpr double timestep = 0.4;
    inline constexpr double speed = 8.0;

}

namespace Physix::Presets
{
    inline constexpr Demo::PresetInfo Binary 
    {
        .id = Preset::Binary,
            .name = "Binary",
            .timestep = Binary::timestep,
            .speed = Binary::speed,
            .method = 1,
            .build = [](Demo::PresetOptions)
            {
                return Binary::build_binary_system();
            }
    };
}
