#include "integrators/leapfrog.h"
#include "plot/animation.h"
#include "demo/presets/catalog.h"
#include "system/simulation.h"
#include "demo/presets/debris/debris_presets.h"

#include <iostream>
#include <string>

int main()
{

    namespace demo = Physix::Demo;
    namespace plot = Physix::Plot;
    namespace presets = Physix::Presets;

    const auto& tidal_preset = presets::TidalDisruption;
    const auto system = tidal_preset.build({});

    const math::LeapfrogIntegrator leapfrog;

    const RecordParams params 
    {
        .name =
            tidal_preset.name, 
            .system = system, 
            .integrator = leapfrog,
            /*
             * Use the preset's 0.01 timestep for finer contact resolution.
             * 6000 steps preserve the 60-unit simulation duration, and
             * saving every 20 steps preserves the 0.2-unit sample interval.
             */
            .dt = tidal_preset.timestep,
            .steps = 6'000,
            .save_every = 20
    };
    const auto history = record_position(params);

    // these 2 structs can be combined into two and the animate funtion can accepts the playback speed as an argument
    const plot::Options plot_options
    {
        .dimension = plot::Dimension::ThreeD,
            .title = std::string(tidal_preset.name),
            .marker_size = 3.0f
    };
    const plot::AnimationOptions ani_otp
    {
        .plot = plot_options,
            .playback_seconds = 3.0f
    };
    plot::animate(history, ani_otp);
}
