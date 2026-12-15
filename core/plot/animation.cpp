/**
 * @file
 * @brief Draws recorded positions in a single plot window.
 */

#include "plot/animation.h"
#include "plot/plot_backends.h"
#include "system/simulation.h"

#ifdef PHYSIX_HAS_MATPLOT
#include "plot/plot_figure.h"
#include <matplot/matplot.h>
#include <thread>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace Physix::Plot
{
    namespace
    {
        /**
         * @brief Finds fixed, equally scaled axis limits for all visible coordinates.
         * @param snapshots Nonempty sequence of frames to scan.
         * @param three_dimensional Whether to include the Z coordinates.
         * @return Minimum and maximum display coordinates for each axis.
         * @throws std::invalid_argument If a frame is empty, malformed or nonfinite.
         */
        detail::AnimationLimits animation_limits(
            std::span<const PositionSnapshot> snapshots, bool three_dimensional)
        {
            const double infinity = std::numeric_limits<double>::infinity();
            const std::size_t dimensions = three_dimensional ? 3 : 2;
            detail::AnimationLimits limits {{{infinity, -infinity},
                                                        {infinity, -infinity},
                                                        {infinity, -infinity}}};

            // Scan the entire recording so distant points are visible without rescaling each frame.
            for (const auto& [x, y, z] : snapshots)
            {
                if (x.empty() || x.size() != y.size() || (three_dimensional && x.size() != z.size()))
                    throw std::invalid_argument("Animation frames require matching, nonempty coordinate arrays.");

                const std::array<std::span<const double>, 3> coordinates {x, y, z};
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    auto& [lower, upper] = limits[axis];
                    for (const double value : coordinates[axis])
                    {
                        if (!std::isfinite(value))
                            throw std::invalid_argument("Animation coordinates must be finite.");
                        lower = std::min(lower, value);
                        upper = std::max(upper, value);
                    }
                }
            }

            // Use the widest axis to set the same distance scale and padding on every axis.
            double half_width = 0.0;
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                const auto [lower, upper] = limits[axis];
                half_width = std::max(half_width, upper - std::midpoint(lower, upper));
            }
            half_width = half_width > 0.0 ? 1.05 * half_width : 1.0;

            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                auto& [lower, upper] = limits[axis];
                const double center = std::midpoint(lower, upper);
                lower = center - half_width;
                upper = center + half_width;
                if (!std::isfinite(lower) || !std::isfinite(upper) || lower == upper)
                    throw std::invalid_argument("Animation axis limits are outside the display range.");
            }
            if (!three_dimensional)
                limits[2] = {-half_width, half_width};
            return limits;
        }
    }

    void animate(const PositionHistory& history, const AnimationOptions& options)
    {
        // Both arrays share a frame index. Playback needs only positions and their timestamps.
        animate(history.snapshots, history.times, options.playback_seconds, options.plot);
    }

    void animate(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                 double playback_seconds, const Options& options)
    {
        if (snapshots.empty() || snapshots.size() != times.size() || !std::isfinite(times.front()))
            throw std::invalid_argument("Animation requires one finite timestamp per saved frame.");
        for (std::size_t frame = 1; frame < times.size(); ++frame)
        {
            if (!std::isfinite(times[frame]) || times[frame] <= times[frame - 1])
                throw std::invalid_argument("Animation timestamps must increase from frame to frame.");
        }

        const double simulation_duration = times.back() - times.front();
        using Clock = std::chrono::steady_clock;
        const std::chrono::duration<double> playback_duration(playback_seconds);
        if (!std::isfinite(simulation_duration) || !std::isfinite(playback_seconds) || playback_seconds <= 0.0 ||
            playback_duration >= Clock::time_point::max() - Clock::now())
            throw std::invalid_argument("Animation requires a finite, positive playback duration.");
        if (!std::isfinite(options.marker_size) || options.marker_size <= 0.0f ||
            !options.points.empty() || options.show_legend)
            throw std::invalid_argument("Animation requires a positive marker size and a shared marker style.");

        const bool three_dimensional = options.dimension == Dimension::ThreeD;
        [[maybe_unused]] const auto limits = animation_limits(snapshots, three_dimensional);
        switch (detail::resolve_backend(options.backend))
        {
            case Backend::ImPlot3D:
#ifdef PHYSIX_HAS_IMPLOT3D
                return detail::implot3d_animation(snapshots, times, playback_seconds, options, limits);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_IMPLOT3D to use the ImPlot3D backend.");
#endif
            case Backend::Matplot:
                break;
            default:
                throw std::invalid_argument("Unknown plot backend.");
        }
#ifdef PHYSIX_HAS_MATPLOT
        const auto figure = detail::make_figure(options.title);
        const auto axes = matplot::gca();
        const auto& [x, y, z] = snapshots.front();
        const auto points = three_dimensional ? axes->scatter3(x, y, z) : axes->scatter(x, y);
        points->marker_size(options.marker_size);
        points->marker_face(options.filled);

        detail::apply_axes_options(axes, options);
        axes->axis(matplot::equal);
        axes->xlim(limits[0]);
        axes->ylim(limits[1]);
        if (three_dimensional)
            axes->zlim(limits[2]);

        // Draw the initial state immediately, then advance the same scatter plot without an input pause.
        detail::display_figure(figure, snapshots.size() == 1);
        const auto start = Clock::now();
        for (std::size_t frame = 1; frame < snapshots.size(); ++frame)
        {
            const auto& [frame_x, frame_y, frame_z] = snapshots[frame];

            // Replace the coordinates on the existing scatter series before drawing the next frame.
            points->x_data(frame_x);
            points->y_data(frame_y);
            if (three_dimensional)
                points->z_data(frame_z);

            // Schedule against the first frame so render time does not accumulate between frames.
            const double fraction = (times[frame] - times.front()) / simulation_duration;
            const auto offset = std::chrono::duration_cast<Clock::duration>(fraction * playback_duration);
            std::this_thread::sleep_until(start + offset);
            detail::display_figure(figure, frame + 1 == snapshots.size());
        }
#else
        throw std::logic_error("Enable PHYSIX_ENABLE_MATPLOT to use the Matplot++ backend.");
#endif
    }
}
