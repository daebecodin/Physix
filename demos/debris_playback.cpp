#include "integrators/leapfrog.h"
#include "plot/animation.h"
#include "system/debris_presets.h"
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

    const auto system = moon_disk ? Physix::Debris::build_moon_disk() : Physix::Debris::build_tidal_disruption();
    const auto name = moon_disk ? "Moon-forming disk" : "Tidal disruption";
    const math::LeapfrogIntegrator leapfrog;
    const auto history = record_position({.name = name, .system = system, .integrator = leapfrog,
                                          .dt = Physix::Debris::timestep,
                                          .steps = moon_disk ? 2'000u : 3'000u, .save_every = 10});
    Physix::Plot::animate(history, {
        .plot = {.dimension = Physix::Plot::Dimension::ThreeD, .title = name, .marker_size = 3.0f}
    });
}
