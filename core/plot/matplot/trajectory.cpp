#include "plot/trajectory.h"
#include "matplot_backend.h"
#include "plot_text.h"
#include "plot/energy.h"
#include "system/simulation.h"
#include <iostream>
#include <matplot/matplot.h>

void Physix::Plot::detail::MatplotBackend::trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                                            const Options& options, bool wait) const
{
    const bool is_3d = options.dimension == Dimension::ThreeD;

    const auto figure = matplot::figure(true);
    figure->name(name);
    figure->number_title(false);
    /*
     * prevents flood of GNU Plot errors
     *
     * not a fix but works
     */
    figure->backend()->run_command("unset warnings");

    const auto axes = matplot::gca();
    // Keep the earlier lines on the axes when adding another body or the endpoint markers.
    axes->hold(true);

    Position final_positions;

    /*
     * Draw one line per body and collect one endpoint per nonempty path.
     */
    for (const auto& [x, y, z] : paths)
    {
        /*
         * Skip empty paths so there is no attempt to read a last sample or draw an empty line.
         */
        if (x.empty())
        {
            continue;
        }

        // The last entry in each coordinate vector comes from the same saved timestep.
        final_positions.x.push_back(x.back());
        final_positions.y.push_back(y.back());

        if (is_3d)
        {
            // A 2D path can leave its Z coordinates empty.
            final_positions.z.push_back(z.back());
        }

        if (is_3d)
        {
            // Connect the XYZ points in the order they were saved.
            axes->plot3(x, y, z);
        }
        else
        {
            // Project the same path onto the XY plane by leaving out Z.
            axes->plot(x, y);
        }
    }

    if (is_3d)
    {
        // Apply the Z label and camera once, after all the paths are drawn.
        axes->zlabel(detail::plot_text(options.z_label));
        axes->view(options.azimuth, options.elevation);
    }

    const auto& [final_x, final_y, final_z] = final_positions;
    if (!final_x.empty())
    {
        // Draw all the endpoints together as one scatter series on the same axes.
        if (is_3d)
        {
            axes->scatter3(final_x, final_y, final_z);
        }
        else
        {
            axes->scatter(final_x, final_y);
        }
    }

    axes->title(detail::plot_text(options.title));
    axes->xlabel(detail::plot_text(options.x_label));
    axes->ylabel(detail::plot_text(options.y_label));
    // Equal axis scaling keeps the plot from stretching the orbit.
    axes->axis(matplot::equal);

    if (wait)
    {
        figure->show();
    }
    else
    {
        figure->draw();
    }
}

void Physix::Plot::detail::MatplotBackend::trajectories(std::span<const std::string_view> names,
                                                       std::span<const std::vector<Trajectory>> path_sets,
                                                       const Options& options,
                                                       std::span<const PositionHistory> runs) const
{
    for (std::size_t i = 0; i < path_sets.size(); ++i)
    {
        trajectory(names[i], path_sets[i], options, false);
        if (!runs.empty())
        {
            relative_energy_error(runs[i].times, runs[i].energies, false);
        }
    }
    std::cin.get();
}
