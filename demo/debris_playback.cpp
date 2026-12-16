#include "integrators/leapfrog.h"
#include "plot/animation.h"
#include "demo/presets/catalog.h"
#include "system/simulation.h"

#include <iostream>
#include <string_view>

int main(int argc, char** argv)
{
    const bool moon_disk = argc == 2 && std::string_view(argv[1]) == "--moon-disk";
    if (argc > 1 && !moon_disk)
    {
        std::cerr << "Usage: debris_playback [--moon-disk]\n";
        return 1;
    }

    namespace demo = Physix::Demo;
    namespace plot = Physix::Plot;
    const auto& preset = demo::preset_info(moon_disk ? Preset::MoonDisk : Preset::TidalDisruption);
    const auto system = demo::build_preset(preset.id);
    const math::LeapfrogIntegrator leapfrog;
    const auto history = record_position({.name = preset.name, .system = system, .integrator = leapfrog,
                                          .dt = preset.timestep,
                                          .steps = moon_disk ? 2'000u : 3'000u, .save_every = 10});
    plot::animate(history, {
        .plot = {.dimension = plot::Dimension::ThreeD, .title = preset.name, .marker_size = 3.0f}
    });
}
