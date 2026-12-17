/*
 * 
 */
#pragma once

#include "core/system/system.h"
#include "demo/presets/catalog.h"
#include "demo/presets/preset.h"

namespace Physix::TracerDisk
{
    System<double> build_tracer_disk(Demo::PresetOptions options);
    
    /*
     * At 0.05, Leapfrog has a maximum relative position error of about
     * 0.037% after 24 model time units for the default 4096-tracer disk.
     * This takes one fifth as many steps as 0.01. RK4 is more accurate at
     * the same timestep. Euler needs a substantially smaller step.
     */
    inline constexpr double timestep = 0.05;
    inline constexpr double speed = 8.0;
}

namespace Physix::Presets
{
   inline constexpr Demo::PresetInfo TracerDisk
   {
       .id = Preset::TracerDisk,
           .name = "Tracer Disk",
           .timestep = TracerDisk::timestep,
           .speed = TracerDisk::speed,
           .method = 1,
           .tracer_disk = true,
           .build = [](Demo::PresetOptions options)
           {
               return TracerDisk::build_tracer_disk(options);
           }
   };
}
