#pragma once

#include "plot/position_plot.h"
#include <matplot/util/handle_types.h>
#include <optional>
#include <string_view>

namespace Physix::Plot::detail
{
    /**
     * @brief Creates a figure that draws after its data and labels are set.
     * @param window_name Window title, if supplied.
     * @param suppress_warnings Whether to mute Gnuplot warnings for this figure.
     */
    matplot::figure_handle make_figure(std::optional<std::string_view> window_name = std::nullopt,
                                      bool suppress_warnings = true);

    /** @brief Draws a figure and waits for input when requested. */
    void display_figure(const matplot::figure_handle& figure, bool wait);

    /** @brief Sets or clears the axis titles while preserving tick labels. */
    void apply_axis_labels(const matplot::axes_handle& axes, const Options& options);

    /** @brief Applies the plot title, axis labels, and 3D camera settings. */
    void apply_axes_options(const matplot::axes_handle& axes, const Options& options);
}
