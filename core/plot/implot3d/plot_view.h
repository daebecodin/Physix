#pragma once

#include "plot/position_plot.h"
#include <implot3d.h>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Physix::Plot::detail::implot3d
{
    struct BodyMarker
    {
        std::string_view name;
        std::string_view details;
        ImPlot3DPoint position;
    };

    int plot_count(std::size_t count);
    std::array<double, 2> view_angles(const Options& options);
    bool begin_plot(const char* title, const Options& options, bool equal_scale = true,
                    std::optional<bool> show_legend = {});
    void handle_legend_input();
    ImPlot3DSpec marker_style(const Options& options);
    std::vector<std::string> particle_names(std::size_t count);
    void show_body_hover(std::span<const BodyMarker> markers, const Options& options,
                         std::optional<double> time = {});
}
