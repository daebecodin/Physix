#pragma once

#include "plot/plot_backends.h"

namespace Physix::Plot::detail
{
    class ImPlot3DBackend final : public Plotter
    {
    public:
        void trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                        const Options& options, bool wait) const override;
        void trajectories(std::span<const std::string_view> names,
                          std::span<const std::vector<Trajectory>> path_sets,
                          const Options& options, std::span<const PositionHistory> runs) const override;
    };

    void implot3d_positions(const std::vector<double>& x, const std::vector<double>& y,
                            const std::vector<double>& z, const Options& options);
    void implot3d_performance(std::span<const PerformanceCurve> curves);
    void implot3d_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                            double playback_seconds, const Options& options, const AnimationLimits& limits);
}
