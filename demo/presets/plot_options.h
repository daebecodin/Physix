#pragma once

#include "demo/presets/catalog.h"

#include <format>
#include <iostream>
#include <string_view>
#include <unordered_set>

namespace Physix::Demo
{
    namespace plot = Physix::Plot;

    inline plot::Options preset_plot_options(const PresetInfo& preset, const System<double>& system,
                                             plot::Dimension dimension)
    {
        plot::Options options;
        options.dimension = dimension;
        const bool astronomical = preset.units != UnitSystem::Model;
        options.x_label = astronomical ? "x (AU)" : "x";
        options.y_label = astronomical ? "y (AU)" : "y";
        options.z_label = astronomical ? "z (AU)" : "z";
        const auto& batch = system.particle_batch();
        const auto names = batch.names();

        // Plot a disk as one scatter series when its parcels share the same name.
        const std::unordered_set<std::string_view> distinct(names.begin(), names.end());
        if (distinct.size() == names.size())
        {
            options.show_legend = !names.empty();
            for (std::size_t i = 0; i < names.size(); ++i)
            {
                options.points.push_back({
                    .label = names[i],
                    .tooltip = std::format("Mass {:.6g}{}", batch.masses()[i], astronomical ? " solar masses" : "")
                });
            }
        }
        return options;
    }

    inline int plot_preset_snapshot(int argc, char** argv, plot::Dimension dimension)
    {
        const auto* preset = argc == 2 ? &preset_info(Preset::SolarSystem) : find_preset(argv[2]);
        if (argc > 3 || std::string_view(argv[1]) != "--snapshot" || !preset)
        {
            std::cerr << "Usage: " << argv[0] << " [--snapshot [preset name]]\n";
            for (const auto& entry : preset_catalog())
            {
                std::cerr << "  " << entry.name << '\n';
            }
            return 1;
        }
        const auto system = build_preset(preset->id);
        auto options = preset_plot_options(*preset, system, dimension);
        options.title = preset->name;
        system.plot(options);
        return 0;
    }
}
