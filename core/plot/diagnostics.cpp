#include "plot/diagnostics.h"
#include "plot/plot_figure.h"
#include "plot/plot_text.h"
#include <matplot/matplot.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    struct PerformancePoint
    {
        double dt;
        double log_energy_error;
        double log_runtime_seconds;
    };

    using PerformanceCurves = std::map<std::string, std::vector<PerformancePoint>>;

    void check_samples(const PositionHistory& history, std::size_t count)
    {
        if (history.times.empty() || history.times.size() != count)
            throw std::invalid_argument("Each saved time needs one diagnostic sample.");
    }

    PerformanceCurves group_performance_points(std::span<const IntegratorBenchmarkResult> timings)
    {
        if (timings.empty())
            throw std::invalid_argument("Provide at least one integrator benchmark result.");

        PerformanceCurves curves;
        for (const auto& timing : timings)
        {
            const double error = timing.final_relative_energy_error;
            if (!std::isfinite(error) || error <= 0.0 ||
                !std::isfinite(timing.milliseconds) || timing.milliseconds <= 0.0 ||
                !std::isfinite(timing.dt) || timing.dt <= 0.0)
            {
                throw std::invalid_argument(
                    "Integrator performance requires positive, finite energy errors, runtimes, and timesteps.");
            }

            // Transform before Matplot++ serializes the data so tiny errors retain their precision.
            // Subtracting three from log10(milliseconds) converts the runtime to log10(seconds).
            curves[timing.name].push_back({timing.dt, std::log10(error), std::log10(timing.milliseconds) - 3.0});
        }

        return curves;
    }

    void draw_performance_curve(const matplot::axes_handle& axes, std::string_view name,
                                std::vector<PerformancePoint>& points, std::string_view style)
    {
        std::ranges::sort(points, {}, &PerformancePoint::dt);
        std::vector<double> energy_errors;
        std::vector<double> runtimes;
        energy_errors.reserve(points.size());
        runtimes.reserve(points.size());
        for (const auto& point : points)
        {
            energy_errors.push_back(point.log_energy_error);
            runtimes.push_back(point.log_runtime_seconds);
        }

        const auto curve = axes->plot(energy_errors, runtimes, style);
        curve->display_name(Physix::Plot::detail::plot_text(name));
        curve->color(matplot::color::black);
        curve->marker_face(true);
        curve->marker_size(8.0f);
        curve->line_width(1.5f);
    }
}

namespace Physix::Plot
{
    void angular_momentum(const PositionHistory& history, bool wait)
    {
        check_samples(history, history.angular_momenta.size());
        std::vector<double> magnitudes;
        magnitudes.reserve(history.angular_momenta.size());
        for (const auto& momentum : history.angular_momenta)
            magnitudes.push_back(std::hypot(momentum[0], momentum[1], momentum[2]));

        const auto figure = detail::make_figure();
        const auto axes = matplot::gca();
        axes->position({0.20f, 0.14f, 0.72f, 0.76f});
        axes->plot(history.times, magnitudes);
        axes->xlabel("Time");
        axes->ylabel("Angular momentum magnitude");
        detail::display_figure(figure, wait);
    }

    void angular_momentum_conservation(std::span<const AngularMomentumRun> runs, bool wait)
    {
        if (runs.empty())
            throw std::invalid_argument("Provide at least one angular momentum history.");

        // Check each baseline before creating the comparison figure.
        for (const auto& run : runs)
        {
            check_samples(run.history, run.history.angular_momenta.size());
            const auto& initial = run.history.angular_momenta.front();
            const double magnitude = std::hypot(initial[0], initial[1], initial[2]);
            if (!std::isfinite(magnitude) || magnitude == 0.0)
                throw std::invalid_argument("Initial angular momentum must be finite and nonzero.");
        }

        const auto figure = detail::make_figure();
        const auto axes = matplot::gca();
        axes->hold(true);
        for (const auto& run : runs)
        {
            const auto& momenta = run.history.angular_momenta;
            const auto& initial = momenta.front();
            const double baseline = std::hypot(initial[0], initial[1], initial[2]);
            std::vector<double> errors;
            errors.reserve(momenta.size());
            for (const auto& momentum : momenta)
            {
                const double drift = std::hypot(momentum[0] - initial[0], momentum[1] - initial[1],
                                                momentum[2] - initial[2]) / baseline;
                // Transform before plotting so Matplot++'s text output preserves tiny errors.
                errors.push_back(std::log10(std::max(drift, std::numeric_limits<double>::epsilon())));
            }

            std::ostringstream label;
            label << run.integrator << " (dt = " << run.dt << ')';
            axes->plot(run.history.times, errors)->display_name(detail::plot_text(label.str()));
        }

        matplot::legend(axes, true);
        axes->xlabel("Time");
        axes->ylabel("log10(Relative angular momentum drift)");
        detail::display_figure(figure, wait);
    }

    void integrator_performance(std::span<const IntegratorBenchmarkResult> timings, bool wait)
    {
        auto curves = group_performance_points(timings);
        const auto figure = detail::make_figure("Integrator performance", /*suppress_warnings=*/true);
        figure->size(800, 500);
        figure->color(matplot::color::white);
        figure->font("Times");
        figure->font_size(12.0f);
        const auto axes = matplot::gca();
        axes->position({0.14f, 0.16f, 0.82f, 0.78f});
        axes->box(true);
        axes->grid(false);
        axes->minor_grid(false);
        axes->hold(true);
        constexpr std::array<std::string_view, 4> styles{"--o", ":s", "-v", "-.d"};
        std::size_t index = 0;
        for (auto& [name, points] : curves)
        {
            draw_performance_curve(axes, name, points, styles[index % styles.size()]);
            ++index;
        }

        axes->xtickformat("10^{%g}");
        axes->ytickformat("10^{%g}");
        axes->xlabel("|(E_f - E_0) / E_0|");
        axes->ylabel("Median runtime (s)");
        const auto legend = matplot::legend(axes, true);
        legend->location(matplot::legend::general_alignment::bottomleft);
        detail::display_figure(figure, wait);
    }

    void eccentricity_evolution(const PositionHistory& history, bool wait)
    {
        check_samples(history, history.orbits.size());
        const auto initial_period = history.orbits.front().period;
        if (!initial_period || !std::isfinite(*initial_period) || *initial_period <= 0.0)
            throw std::invalid_argument("The selected pair needs a finite initial orbital period.");

        std::vector<double> elapsed_orbits;
        const double initial_eccentricity = history.orbits.front().eccentricity;
        std::vector<double> eccentricity_changes;
        std::vector<double> period_changes;
        elapsed_orbits.reserve(history.times.size());
        eccentricity_changes.reserve(history.times.size());
        period_changes.reserve(history.times.size());
        for (std::size_t i = 0; i < history.times.size(); ++i)
        {
            elapsed_orbits.push_back((history.times[i] - history.times.front()) / *initial_period);
            // Scale small changes before handing them to the plotting backend.
            eccentricity_changes.push_back(1e6 * (history.orbits[i].eccentricity - initial_eccentricity));
            const double period = history.orbits[i].period.value_or(std::numeric_limits<double>::quiet_NaN());
            // A missing period leaves a gap for an unbound state.
            period_changes.push_back(1e6 * (period / *initial_period - 1.0));
        }

        const auto figure = detail::make_figure();
        const auto eccentricity_axes = figure->add_subplot({0.20f, 0.56f, 0.72f, 0.34f});
        eccentricity_axes->plot(elapsed_orbits, eccentricity_changes);
        std::ostringstream title;
        title << "Eccentricity change from " << std::setprecision(8) << initial_eccentricity;
        eccentricity_axes->title(title.str());
        eccentricity_axes->ylabel("Eccentricity change (x 1e-6)");

        const auto period_axes = figure->add_subplot({0.20f, 0.14f, 0.72f, 0.34f});
        period_axes->plot(elapsed_orbits, period_changes);
        period_axes->xlabel("Elapsed time / initial orbital period");
        period_axes->ylabel("Orbital period change (ppm)");
        detail::display_figure(figure, wait);
    }


    void plot(std::span<const AngularMomentumRun> comparisons)
    {
        bool empty = comparisons.empty();
        if (empty)
        {
            throw std::invalid_argument("Nothing to plot");
        }

        const auto& history = comparisons.front().history;

        

        

    }
}
