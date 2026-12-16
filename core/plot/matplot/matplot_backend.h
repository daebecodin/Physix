#pragma once

#include "plot/plot_backends.h"

namespace Physix::Plot::detail
{
    class MatplotBackend final : public Plotter
    {
    public:
        void trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                        const Options& options, bool wait) const override;
        void trajectories(std::span<const std::string_view> names,
                          std::span<const std::vector<Trajectory>> path_sets,
                          const Options& options, std::span<const PositionHistory> runs) const override;
    };

    void matplot_positions(const std::vector<double>& x, const std::vector<double>& y,
                           const std::vector<double>& z, const Options& options);
    void matplot_performance(std::span<const PerformanceCurve> curves, bool wait);
    void matplot_energy_error(const std::vector<double>& times, const std::vector<double>& energies,
                              bool wait, bool show_axis_labels);
    void matplot_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                           double playback_seconds, const Options& options, const AnimationLimits& limits);
}
