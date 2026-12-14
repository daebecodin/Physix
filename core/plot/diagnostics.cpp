#include "plot/diagnostics.h"
#include "plot/plot_figure.h"
#include "plot/plot_text.h"
#include <matplot/matplot.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    void check_samples(const PositionHistory& history, std::size_t count)
    {
        if (history.times.empty() || history.times.size() != count)
            throw std::invalid_argument("Each saved time needs one diagnostic sample.");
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

    void integrator_runtime(std::span<const IntegratorTiming> timings, bool wait)
    {
        if (timings.empty())
            throw std::invalid_argument("Provide at least one integrator timing.");

        std::vector<double> positions;
        std::vector<double> durations;
        std::vector<std::string> names;
        positions.reserve(timings.size());
        durations.reserve(timings.size());
        names.reserve(timings.size());
        for (const auto& timing : timings)
        {
            positions.push_back(static_cast<double>(positions.size() + 1));
            durations.push_back(timing.milliseconds);
            names.push_back(detail::plot_text(timing.name));
        }

        const auto figure = detail::make_figure();
        const auto axes = matplot::gca();
        axes->bar(positions, durations);
        axes->xticks(positions);
        axes->xticklabels(names);
        axes->xlabel("Integrator");
        axes->ylabel("Median stepping time (ms)");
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
