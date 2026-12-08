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
 * @brief Renders position snapshots using Matplot++.
 */

namespace {

/// Sends point annotations during the draw, after Matplot++ prepares the axes.
class AnnotatedPoint : public matplot::line
{
public:
    using matplot::line::line;

    std::string set_variables_string() override
    {
        return annotations;
    }

    std::string annotations;
};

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

std::string annotation(std::size_t id, std::string_view text,
                       const std::array<double, 3>& position, bool three_dimensional,
                       std::string_view style)
{
    if (text.empty())
    {
        return {};
    }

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

void Physix::Plot::positions(const std::vector<double>& x, const std::vector<double>& y,
                            const std::vector<double>& z, const Options& options)
{
    const bool three_dimensional = options.dimension == Dimension::ThreeD;
    if (x.size() != y.size() || (three_dimensional && x.size() != z.size()))
    {
        throw std::invalid_argument("Plot coordinate arrays must have the same size.");
    }
    if (!options.points.empty() && options.points.size() != x.size())
    {
        throw std::invalid_argument("Pass one point style per particle, or leave points empty.");
    }
    if (!std::isfinite(options.marker_size) || options.marker_size <= 0.0f)
    {
        throw std::invalid_argument("Plot marker size must be positive and finite.");
    }

    const auto figure = matplot::figure(true);
    const auto axes = matplot::gca();
    axes->hold(true);

    if (options.points.empty() && !x.empty())
    {
        const auto points = three_dimensional ? axes->scatter3(x, y, z) : axes->scatter(x, y);
        points->marker_size(options.marker_size);
        points->marker_face(options.filled);
    }

    for (std::size_t index = 0; index < options.points.size(); ++index)
    {
        const auto& style = options.points[index];
        const auto point = std::make_shared<AnnotatedPoint>(
            axes, std::vector{x[index]}, std::vector{y[index]}, "o");
        point->marker_size(options.marker_size);
        point->marker_face(options.filled);
        if (style.color)
        {
            point->marker_color(*style.color);
            point->marker_face_color(*style.color);
        }
        if (three_dimensional)
        {
            point->z_data({z[index]});
        }

        const std::array position{x[index], y[index], three_dimensional ? z[index] : 0.0};
        if (std::ranges::all_of(position, [](double value) { return std::isfinite(value); }))
        {
            const std::size_t id = 2 * index + 1;
            point->annotations = annotation(id, style.label, position, three_dimensional,
                                            "offset char 1,1 front noenhanced");
            point->annotations += annotation(id + 1, style.tooltip, position, three_dimensional,
                                             "hypertext point pt 7 ps 1 lc rgb \"0xff000000\" front");
        }
        point->display_name(plot_text(style.legend_label.empty() ? style.label : style.legend_label));
        axes->emplace_object(point);
    }

    axes->title(plot_text(options.title));
    axes->xlabel(plot_text(options.x_label));
    axes->ylabel(plot_text(options.y_label));
    if (three_dimensional)
    {
        axes->zlabel(plot_text(options.z_label));
        axes->view(options.azimuth, options.elevation);
    }
    if (options.show_legend)
    {
        matplot::legend(axes, true);
    }
    figure->show();
}
