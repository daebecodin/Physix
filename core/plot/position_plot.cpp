#include "position_plot.h"

#include <matplot/matplot.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>

/**
 * @file
 * @brief Renders particle snapshots and trajectories using Matplot++.
 */

namespace {

    /**
     * @brief A Matplot++ point that carries a label and hover text.
     * @details Sends the Gnuplot label commands after Matplot++ prepares the axes.
     */
    class AnnotatedPoint : public matplot::line
    {
        public:
            using matplot::line::line;

            /**
             * @brief Supplies the annotation commands when Matplot++ draws the point.
             * @return The stored Gnuplot commands, or an empty string if no annotations were set.
             */
            std::string set_variables_string() override
            {
                return annotations;
            }

            std::string annotations; ///< Commands for this point's label and hover text.
    };

    /**
     * @brief Escapes backslashes and line breaks in plot text.
     * @param text Text to prepare for the plot.
     * @return A copy with backslashes, newlines, and carriage returns escaped.
     */
    std::string plot_text(std::string_view text)
    {
        std::string result;
        for (const char character : text)
        {
            switch (character)
            {
                case '\\': result += "\\\\"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                default: result += character; break;
            }
        }
        return result;
    }

    /**
     * @brief Builds a Gnuplot label command at a particle's position.
     * @param id Unique Gnuplot label ID within the plot.
     * @param text Label or tooltip text.
     * @param position XYZ coordinates in plot units.
     * @param three_dimensional Whether to include the Z coordinate.
     * @param style Gnuplot options for the label or tooltip.
     * @return The command, or an empty string when the text is empty.
     */
    std::string annotation(std::size_t id, std::string_view text,
            const std::array<double, 3>& position, bool three_dimensional,
            std::string_view style)
    {
        if (text.empty())
        {
            return {};
        }

        // Write coordinates with a decimal point and enough digits to preserve precision.
        std::ostringstream command;
        command.imbue(std::locale::classic());
        command << std::setprecision(std::numeric_limits<double>::max_digits10);
        command << "set label " << id << " \"" << matplot::escape(plot_text(text))
            << "\" at first " << position[0] << ',' << position[1];
        if (three_dimensional)
        {
            command << ',' << position[2];
        }
        command << ' ' << style << '\n';
        return command.str();
    }

}

/**
 * @details Draws default markers in one scatter series. With per-particle styles,
 * each marker is drawn separately so it can carry its own label and tooltip.
 */
void Physix::Plot::positions(const std::vector<double>& x, const std::vector<double>& y,
        const std::vector<double>& z, const Options& options)
{
    const bool three_dimensional = options.dimension == Dimension::ThreeD;
    if (x.size() != y.size() || (three_dimensional && x.size() != z.size()))
    {
        // Each particle needs one coordinate for every displayed axis.
        throw std::invalid_argument("Plot coordinate arrays must have the same size.");
    }
    if (!options.points.empty() && options.points.size() != x.size())
    {
        // A style and its particle share the same index.
        throw std::invalid_argument("Pass one point style per particle, or leave points empty.");
    }
    if (!std::isfinite(options.marker_size) || options.marker_size <= 0.0f)
    {
        throw std::invalid_argument("Plot marker size must be positive and finite.");
    }

    const auto figure = matplot::figure(true);
    const auto axes = matplot::gca();
    // Keep all of the individual markers on the same axes.
    axes->hold(true);

    if (options.points.empty() && !x.empty())
    {
        // One scatter series can share its marker size and fill across all particles.
        const auto points = three_dimensional ? axes->scatter3(x, y, z) : axes->scatter(x, y);
        points->marker_size(options.marker_size);
        points->marker_face(options.filled);
    }

    for (std::size_t index = 0; index < options.points.size(); ++index)
    {
        // Give this particle its own marker so it can carry its own annotations.
        const auto& style = options.points[index];
        const auto point = std::make_shared<AnnotatedPoint>(
                axes, std::vector{x[index]}, std::vector{y[index]}, "o");
        point->marker_size(options.marker_size);
        point->marker_face(options.filled);
        if (style.color)
        {
            // Apply the particle's color to both the marker outline and the fill.
            point->marker_color(*style.color);
            point->marker_face_color(*style.color);
        }
        if (three_dimensional)
        {
            // The marker starts with XY coordinates. Attach Z for the 3D view.
            point->z_data({z[index]});
        }

        const std::array position{x[index], y[index], three_dimensional ? z[index] : 0.0};
        // Only send label commands when Gnuplot has a finite point to anchor them to.
        if (std::ranges::all_of(position, [](double value) { return std::isfinite(value); }))
        {
            // Reserve separate Gnuplot label IDs for the visible text and the tooltip.
            const std::size_t id = 2 * index + 1;
            point->annotations = annotation(id, style.label, position, three_dimensional,
                    "offset char 1,1 front noenhanced");
            point->annotations += annotation(id + 1, style.tooltip, position, three_dimensional,
                    "hypertext point pt 7 ps 1 lc rgb \"0xff000000\" front");
        }
        // Use the visible label when the particle has no separate legend label.
        point->display_name(plot_text(style.legend_label.empty() ? style.label : style.legend_label));
        axes->emplace_object(point);
    }

    axes->title(plot_text(options.title));
    axes->xlabel(plot_text(options.x_label));
    axes->ylabel(plot_text(options.y_label));
    if (three_dimensional)
    {
        // Set a common camera angle for all particles in the 3D view.
        axes->zlabel(plot_text(options.z_label));
        axes->view(options.azimuth, options.elevation);
    }
    if (options.show_legend)
    {
        matplot::legend(axes, true);
    }
    figure->show();
}

/**
 * @brief Draws each body's trajectory and marks its final position.
 * @details All bodies share one figure. A 2D plot shows their paths in the XY plane.
 * @param paths One coordinate history per body, with samples in time order.
 * @param options Plot dimension, axis labels, title, and 3D view settings.
 * @throws std::invalid_argument If the coordinate arrays used by the plot have different lengths.
 */
void Physix::Plot::trajectory(const std::vector<Trajectory>& paths, const Options& options)
{
    const bool is_3d = options.dimension == Dimension::ThreeD;


    const auto figure = matplot::figure(true);
    const auto axes = matplot::gca();
    // Keep the earlier lines on the axes when adding another body or the endpoint markers.
    axes->hold(true);

    Position final_positions;

    /*
     * Draw one line per body and collect one endpoint per nonempty path.
     */
    for (const auto& path : paths)
    {
        if (path.x.size() != path.y.size() || (is_3d && path.x.size() != path.z.size()))
        {
            // Each sample needs a coordinate for every axis used by the plot.
            throw std::invalid_argument("Plot coordinate arrays must have the same size.");
        }

        /*
         * Skip empty paths so there is no attempt to read a last sample or draw an empty line.
         */
        if (path.x.empty())
        {
            continue;
        }

        // The last entry in each coordinate vector comes from the same saved timestep.
        final_positions.x.push_back(path.x.back());
        final_positions.y.push_back(path.y.back());

        if (is_3d)
        {
            // A 2D path can leave its Z coordinates empty.
            final_positions.z.push_back(path.z.back());
        }

        if (is_3d)
        {
            // Connect the XYZ points in the order they were saved.
            axes->plot3(path.x, path.y, path.z);

        }
        else
        {
            // Project the same path onto the XY plane by leaving out Z.
            axes->plot(path.x, path.y);
        }
    }

    if (is_3d)
    {
        // Apply the Z label and camera once, after all the paths are drawn.
        axes->zlabel(plot_text(options.z_label));
        axes->view(options.azimuth, options.elevation);

    }

    if (!final_positions.x.empty())
    {
        // Draw all the endpoints together as one scatter series on the same axes.
        if (is_3d)
        {
            axes->scatter3(final_positions.x, final_positions.y, final_positions.z);
        }
        else
        {
            axes->scatter(final_positions.x, final_positions.y);
        }
    }

    axes->title(plot_text(options.title));
    axes->xlabel(plot_text(options.x_label));
    axes->ylabel(plot_text(options.y_label));
    // Equal axis scaling keeps the plot from stretching the orbit.
    axes->axis(matplot::equal);
    // Show the figure once all lines, markers, and labels are ready.
    figure->show();
}
