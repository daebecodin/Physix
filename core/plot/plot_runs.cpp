#include "plot/plot_runs.h"
#include "math/numerical.h"
#include "plot/paths.h"
#include "plot/plot_backends.h"
#include "plot/diagnostics.h"
#include "plot/validation.h"
#ifdef PHYSIX_HAS_MATPLOT
#include "plot/matplot/matplot_backend.h"
#endif
#ifdef PHYSIX_HAS_IMPLOT3D
#include "plot/implot3d/implot3d_backend.h"
#endif
#include <algorithm>
#include <cmath>
#include <map>
#include <span>
#include <stdexcept>
#include <string_view>

namespace Physix::Plot
{
    namespace
    {
        void check_coordinates(std::size_t x, std::size_t y, std::size_t z, Dimension dimension)
        {
            if (!detail::coordinates_match(x, y, z, dimension))
            {
                throw std::invalid_argument("Plot coordinate arrays must have the same size.");
            }
        }

        void check_paths(const std::vector<Trajectory>& paths, const Options& options)
        {
            for (const auto& [x, y, z] : paths)
            {
                check_coordinates(x.size(), y.size(), z.size(), options.dimension);
            }
        }

        const detail::Plotter& trajectory_backend(Backend backend)
        {
            switch (detail::resolve_backend(backend))
            {
                case Backend::Default:
                    break;
                case Backend::Matplot:
#ifdef PHYSIX_HAS_MATPLOT
                {
                    static const detail::MatplotBackend plotter;
                    return plotter;
                }
#else
                    throw std::logic_error("Enable PHYSIX_ENABLE_MATPLOT to use the Matplot++ backend.");
#endif
                case Backend::ImPlot3D:
#ifdef PHYSIX_HAS_IMPLOT3D
                {
                    static const detail::ImPlot3DBackend plotter;
                    return plotter;
                }
#else
                    throw std::logic_error("Enable PHYSIX_ENABLE_IMPLOT3D to use the ImPlot3D backend.");
#endif
            }
            throw std::invalid_argument("Unknown plot backend.");
        }

        void plot_paths(std::span<const std::string_view> names,
                        std::span<const std::vector<Trajectory>> path_sets,
                        const Options& options, std::span<const PositionHistory> runs = {})
        {
            if (!detail::sizes_match(names.size(), path_sets))
            {
                throw std::invalid_argument("Each plot needs one name.");
            }
            for (const auto& paths : path_sets)
            {
                check_paths(paths, options);
            }

            trajectory_backend(options.backend).trajectories(names, path_sets, options, runs);
        }
    }

    void positions(const std::vector<double>& x, const std::vector<double>& y,
                   const std::vector<double>& z, const Options& options)
    {
        check_coordinates(x.size(), y.size(), z.size(), options.dimension);
        if (!options.points.empty() && !detail::sizes_match(x.size(), options.points))
        {
            throw std::invalid_argument("Pass one point style per particle, or leave points empty.");
        }
        if (!math::positive_finite(options.marker_size))
        {
            throw std::invalid_argument("Plot marker size must be positive and finite.");
        }

        switch (detail::resolve_backend(options.backend))
        {
            case Backend::Default:
                break;
            case Backend::Matplot:
#ifdef PHYSIX_HAS_MATPLOT
                return detail::matplot_positions(x, y, z, options);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_MATPLOT to use the Matplot++ backend.");
#endif
            case Backend::ImPlot3D:
#ifdef PHYSIX_HAS_IMPLOT3D
                return detail::implot3d_positions(x, y, z, options);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_IMPLOT3D to use the ImPlot3D backend.");
#endif
        }
        throw std::invalid_argument("Unknown plot backend.");
    }

    void plot(const PositionSnapshot& snapshot, const Options& options)
    {
        positions(snapshot.x, snapshot.y, snapshot.z, options);
    }

    void PositionSnapshot::plot(const Options& options) const
    {
        Physix::Plot::plot(*this, options);
    }

    void trajectory(std::string_view name, const std::vector<Trajectory>& paths, const Options& options, bool wait)
    {
        check_paths(paths, options);
        trajectory_backend(options.backend).trajectory(name, paths, options, wait);
    }

    void plot(std::string_view name, const std::vector<Trajectory>& paths, const Options& options)
    {
        trajectory(name, paths, options);
    }

    void plot(std::span<const std::string_view> names,
              std::span<const std::vector<Trajectory>> path_sets, const Options& options)
    {
        plot_paths(names, path_sets, options);
    }

    void plot(std::span<const std::string_view> names, std::span<const PositionHistory> runs, const Options& options)
    {
        if (!detail::sizes_match(names.size(), runs))
        {
            throw std::invalid_argument("Each run needs one figure name.");
        }

        std::vector<std::vector<Trajectory>> path_sets;
        path_sets.reserve(runs.size());
        for (const auto& run : runs)
        {
            if (run.times.empty() || !detail::sizes_match(run.times.size(), run.snapshots, run.energies))
            {
                throw std::invalid_argument("Each recorded time needs a position and an energy sample.");
            }
            const auto count = run.snapshots.front().x.size();
            for (const auto& snapshot : run.snapshots)
            {
                if (!detail::sizes_match(count, snapshot.x, snapshot.y, snapshot.z))
                {
                    throw std::invalid_argument("All saved snapshots need the same number of XYZ coordinates.");
                }
            }
            path_sets.push_back(make_paths(run.snapshots));
        }
        plot_paths(names, path_sets, options, runs);
    }

    void integrator_performance(std::span<const IntegratorBenchmarkResult> timings, bool wait)
    {
        integrator_performance(timings, Backend::Default, wait);
    }

    void integrator_performance(std::span<const IntegratorBenchmarkResult> timings, Backend backend,
                                [[maybe_unused]] bool wait)
    {
        if (timings.empty())
        {
            throw std::invalid_argument("Provide at least one integrator benchmark result.");
        }

        std::map<std::string, std::vector<std::pair<double, double>>> grouped;
        for (const auto& [name, milliseconds, error, dt] : timings)
        {
            const double seconds = milliseconds / 1000.0;
            if (!math::positive_finite(error, seconds, dt))
            {
                throw std::invalid_argument(
                    "Integrator performance requires positive, finite energy errors, runtimes, and timesteps.");
            }
            grouped[name].emplace_back(error, seconds);
        }

        std::vector<detail::PerformanceCurve> curves;
        curves.reserve(grouped.size());
        for (auto& [name, points] : grouped)
        {
            std::ranges::sort(points);
            auto& curve = curves.emplace_back(detail::PerformanceCurve {.name = name});
            curve.energy_errors.reserve(points.size());
            curve.runtimes_seconds.reserve(points.size());
            for (const auto& [error, seconds] : points)
            {
                curve.energy_errors.push_back(error);
                curve.runtimes_seconds.push_back(seconds);
            }
        }

        switch (detail::resolve_backend(backend))
        {
            case Backend::Default:
                break;
            case Backend::Matplot:
#ifdef PHYSIX_HAS_MATPLOT
                return detail::matplot_performance(curves, wait);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_MATPLOT to use the Matplot++ backend.");
#endif
            case Backend::ImPlot3D:
#ifdef PHYSIX_HAS_IMPLOT3D
                if (!wait)
                {
                    throw std::invalid_argument("ImPlot3D performance plots use a window that runs until closed.");
                }
                return detail::implot3d_performance(curves);
#else
                throw std::logic_error("Enable PHYSIX_ENABLE_IMPLOT3D to use the ImPlot3D backend.");
#endif
        }
        throw std::invalid_argument("Unknown plot backend.");
    }
}
