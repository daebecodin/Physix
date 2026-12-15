#pragma once

#include "plot/trajectory.h"

struct PositionHistory;

namespace Physix::Plot::detail
{
    constexpr Backend resolve_backend(Backend backend)
    {
        if (backend != Backend::Default)
            return backend;
#ifdef PHYSIX_HAS_IMPLOT3D
        return Backend::ImPlot3D;
#else
        return Backend::Matplot;
#endif
    }

    struct PerformanceCurve
    {
        std::string name;
        std::vector<double> energy_errors;
        std::vector<double> runtimes_seconds;
    };

    using AnimationLimits = std::array<std::array<double, 2>, 3>;

    void matplot_performance(std::span<const PerformanceCurve> curves, bool wait);
    void implot3d_performance(std::span<const PerformanceCurve> curves);

    void implot3d_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                           double playback_seconds, const Options& options, const AnimationLimits& limits);

    void matplot_positions(const std::vector<double>& x, const std::vector<double>& y,
                           const std::vector<double>& z, const Options& options);
    void matplot_trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                            const Options& options, bool wait);

    void implot3d_positions(const std::vector<double>& x, const std::vector<double>& y,
                            const std::vector<double>& z, const Options& options);
    void implot3d_trajectories(std::span<const std::string_view> names,
                              std::span<const std::vector<Trajectory>> path_sets, const Options& options,
                              std::span<const PositionHistory> runs = {});
}
