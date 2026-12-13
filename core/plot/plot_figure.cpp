#include "plot/plot_figure.h"
#include "plot/plot_text.h"
#include <matplot/matplot.h>
#include <cmath>
#include <stdexcept>

namespace Physix::Plot::detail
{
    matplot::figure_handle make_figure(std::optional<std::string_view> window_name,
                                      bool suppress_warnings)
    {
        const auto figure = matplot::figure(true);
        if (window_name)
        {
            figure->name(*window_name);
            figure->number_title(false);
        }
        if (suppress_warnings)
        {
            // Gnuplot can warn for each row of inline data sent by Matplot++.
            figure->backend()->run_command("unset warnings");
        }

        return figure;
    }

    void display_figure(const matplot::figure_handle& figure, bool wait)
    {
        if (wait)
        {
            figure->show();
        }
        else
        {
            figure->draw();
        }
    }

    void apply_axes_options(const matplot::axes_handle& axes, const Options& options)
    {
        axes->title(plot_text(options.title));
        axes->xlabel(plot_text(options.x_label));
        axes->ylabel(plot_text(options.y_label));
        if (options.dimension == Dimension::ThreeD)
        {
            axes->zlabel(plot_text(options.z_label));
            if (options.camera_offset)
            {
                const auto& [x, y, z] = *options.camera_offset;
                const double length = std::hypot(static_cast<double>(x), y, z);
                if (!std::isfinite(length) || length == 0.0)
                {
                    throw std::invalid_argument("Camera offset must be finite and nonzero.");
                }

                // Normalize in double precision before passing the direction to Matplot++.
                matplot::view(axes, static_cast<float>(x / length),
                              static_cast<float>(y / length), static_cast<float>(z / length));
            }
            else
            {
                axes->view(options.azimuth, options.elevation);
            }
        }
    }
}
