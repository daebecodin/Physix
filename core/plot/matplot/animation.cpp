#include "matplot_backend.h"
#include "plot_figure.h"

#include <chrono>
#include <matplot/matplot.h>
#include <thread>

namespace Physix::Plot::detail
{
    void matplot_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                           double playback_seconds, const Options& options, const AnimationLimits& limits)
    {
        const bool three_dimensional = options.dimension == Dimension::ThreeD;
        const double simulation_duration = times.back() - times.front();
        using Clock = std::chrono::steady_clock;
        const std::chrono::duration<double> playback_duration(playback_seconds);

        const auto figure = make_figure(options.title);
        const auto axes = matplot::gca();
        const auto& [x, y, z] = snapshots.front();
        const auto points = three_dimensional ? axes->scatter3(x, y, z) : axes->scatter(x, y);
        points->marker_size(options.marker_size);
        points->marker_face(options.filled);

        apply_axes_options(axes, options);
        axes->axis(matplot::equal);
        axes->xlim(limits[0]);
        axes->ylim(limits[1]);
        if (three_dimensional)
        {
            axes->zlim(limits[2]);
        }

        // Draw the initial state immediately, then advance the same scatter plot without an input pause.
        display_figure(figure, snapshots.size() == 1);
        const auto start = Clock::now();
        for (std::size_t frame = 1; frame < snapshots.size(); ++frame)
        {
            const auto& [frame_x, frame_y, frame_z] = snapshots[frame];

            // Replace the coordinates on the existing scatter series before drawing the next frame.
            points->x_data(frame_x);
            points->y_data(frame_y);
            if (three_dimensional)
            {
                points->z_data(frame_z);
            }

            // Schedule against the first frame so render time does not accumulate between frames.
            const double fraction = (times[frame] - times.front()) / simulation_duration;
            const auto offset = std::chrono::duration_cast<Clock::duration>(fraction * playback_duration);
            std::this_thread::sleep_until(start + offset);
            display_figure(figure, frame + 1 == snapshots.size());
        }
    }
}
