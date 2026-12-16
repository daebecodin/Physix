/**
 * @file
 * @brief Draws recorded positions in a single plot window.
 */

#include "plot/animation.h"
#include "math/numerical.h"
#include "plot/plot_backends.h"
#include "plot/validation.h"
#include "system/simulation.h"

#ifdef PHYSIX_HAS_MATPLOT
#include "plot/matplot/matplot_backend.h"
#endif
#ifdef PHYSIX_HAS_IMPLOT3D
#include "plot/implot3d/implot3d_backend.h"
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
         * @param dimension Whether to include the Z coordinates.
         * @return Minimum and maximum display coordinates for each axis.
         * @throws std::invalid_argument If a frame is empty, malformed or nonfinite.
         */
        detail::AnimationLimits animation_limits(
            std::span<const PositionSnapshot> snapshots, Dimension dimension)
        {
            const double infinity = std::numeric_limits<double>::infinity();
            const bool three_dimensional = dimension == Dimension::ThreeD;
            const std::size_t dimensions = three_dimensional ? 3 : 2;
            detail::AnimationLimits limits {{{infinity, -infinity},
                                                        {infinity, -infinity},
                                                        {infinity, -infinity}}};

            // Scan the entire recording so distant points are visible without rescaling each frame.
            for (const auto& [x, y, z] : snapshots)
            {
                if (x.empty() || !detail::coordinates_match(x.size(), y.size(), z.size(), dimension))
                {
                    throw std::invalid_argument("Animation frames require matching, nonempty coordinate arrays.");
                }

                const std::array<std::span<const double>, 3> coordinates {x, y, z};
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    auto& [lower, upper] = limits[axis];
                    for (const double value : coordinates[axis])
                    {
                        if (!std::isfinite(value))
                        {
                            throw std::invalid_argument("Animation coordinates must be finite.");
                        }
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
                {
                    throw std::invalid_argument("Animation axis limits are outside the display range.");
                }
            }
            if (!three_dimensional)
            {
                limits[2] = {-half_width, half_width};
            }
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
        if (snapshots.empty() || !detail::sizes_match(snapshots.size(), times) || !std::isfinite(times.front()))
        {
            throw std::invalid_argument("Animation requires one finite timestamp per saved frame.");
        }
        for (std::size_t frame = 1; frame < times.size(); ++frame)
        {
            if (!std::isfinite(times[frame]) || times[frame] <= times[frame - 1])
            {
                throw std::invalid_argument("Animation timestamps must increase from frame to frame.");
            }
        }

        const double simulation_duration = times.back() - times.front();
        using Clock = std::chrono::steady_clock;
        const std::chrono::duration<double> playback_duration(playback_seconds);
        if (!std::isfinite(simulation_duration) || !math::positive_finite(playback_seconds) ||
            playback_duration >= Clock::time_point::max() - Clock::now())
        {
            throw std::invalid_argument("Animation requires a finite, positive playback duration.");
        }
        if (!math::positive_finite(options.marker_size) ||
            !options.points.empty() || options.show_legend)
        {
            throw std::invalid_argument("Animation requires a positive marker size and a shared marker style.");
        }

        [[maybe_unused]] const auto limits = animation_limits(snapshots, options.dimension);
        switch (detail::resolve_backend(options.backend))
        {
            case Backend::ImPlot3D:
#ifdef PHYSIX_HAS_IMPLOT3D
                return detail::implot3d_animation(snapshots, times, playback_seconds, options, limits);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_IMPLOT3D to use the ImPlot3D backend.");
#endif
            case Backend::Matplot:
#ifdef PHYSIX_HAS_MATPLOT
                return detail::matplot_animation(snapshots, times, playback_seconds, options, limits);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_MATPLOT to use the Matplot++ backend.");
#endif
            default:
                throw std::invalid_argument("Unknown plot backend.");
        }
    }
}
