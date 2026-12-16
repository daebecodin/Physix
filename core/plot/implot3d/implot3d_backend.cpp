#include "implot3d_backend.h"
#include "plot_view.h"
#include "plot_window.h"
#include <implot3d.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace Physix::Plot::detail
{
    void implot3d_performance(std::span<const PerformanceCurve> curves)
    {
        std::size_t max_samples = 0;
        double min_error = std::numeric_limits<double>::infinity();
        double min_time = min_error;
        double max_error = 0.0;
        double max_time = 0.0;
        for (const auto& curve : curves)
        {
            implot3d::plot_count(curve.energy_errors.size());
            max_samples = std::max(max_samples, curve.energy_errors.size());
            min_error = std::min(min_error, curve.energy_errors.front());
            max_error = std::max(max_error, curve.energy_errors.back());
            const auto time = std::ranges::minmax_element(curve.runtimes_seconds);
            min_time = std::min(min_time, *time.min);
            max_time = std::max(max_time, *time.max);
        }
        // Pad in decades so the initial view fits the positive data on both log axes.
        const auto padded = [](double lower, double upper) {
            const double low = std::log10(lower);
            const double high = std::log10(upper);
            const double margin = std::max(0.1, 0.05 * (high - low));
            return std::array {std::max(std::numeric_limits<double>::denorm_min(), std::pow(10.0, low - margin)),
                               std::min(std::numeric_limits<double>::max(), std::pow(10.0, high + margin))};
        };
        const auto x = padded(min_error, max_error);
        const auto y = padded(min_time, max_time);
        const std::vector<double> zeros(max_samples, 0.0);
        const Options options {.x_label = "|(E_f - E_0) / E_0|", .y_label = "Median runtime (s)",
                               .show_legend = true, .marker_size = 4.0f};
        const auto marker = implot3d::marker_style(options);

        implot3d::PlotWindow window;
        window.run([&] {
            if (!implot3d::begin_plot("Integrator performance", options, false))
            {
                return;
            }
            ImPlot3D::SetupAxisScale(ImAxis3D_X, ImPlot3DScale_Log10);
            ImPlot3D::SetupAxisScale(ImAxis3D_Y, ImPlot3DScale_Log10);
            ImPlot3D::SetupAxesLimits(x[0], x[1], y[0], y[1], -1.0, 1.0, ImPlot3DCond_Once);
            implot3d::handle_legend_input();
            for (const auto& [name, errors, runtimes] : curves)
            {
                ImPlot3D::PlotLine(name.c_str(), errors.data(), runtimes.data(), zeros.data(),
                                  implot3d::plot_count(errors.size()), marker);
            }
            ImPlot3D::EndPlot();
        });
    }
}
