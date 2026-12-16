#pragma once

#include "plot/trajectory.h"

struct PositionHistory;

namespace Physix::Plot::detail
{
    constexpr Backend resolve_backend(Backend backend)
    {
        if (backend != Backend::Default)
        {
            return backend;
        }
#ifdef PHYSIX_HAS_IMPLOT3D
        return Backend::ImPlot3D;
#else
        return Backend::Matplot;
#endif
    }

    struct PerformanceCurve
    {
        std::string name;
        std::vector<double> energy_errors {};
        std::vector<double> runtimes_seconds {};
    };

    using AnimationLimits = std::array<std::array<double, 2>, 3>;

    class Plotter
    {
    public:
        virtual ~Plotter() = default;
        virtual void trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                                const Options& options, bool wait) const = 0;
        virtual void trajectories(std::span<const std::string_view> names,
                                  std::span<const std::vector<Trajectory>> path_sets,
                                  const Options& options, std::span<const PositionHistory> runs) const = 0;
    };
}
