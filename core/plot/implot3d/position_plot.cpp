#include "implot3d_backend.h"
#include "plot_view.h"
#include "plot_window.h"
#include <implot3d_internal.h>

#include <cmath>
#include <string>
#include <vector>

namespace Physix::Plot::detail
{
    void implot3d_positions(const std::vector<double>& x, const std::vector<double>& y,
                            const std::vector<double>& z, const Options& options)
    {
        const int count = implot3d::plot_count(x.size());
        const bool flat = options.dimension == Dimension::TwoD;
        const std::vector<double> zeros(flat ? x.size() : 0, 0.0);
        const auto* depth = flat ? zeros.data() : z.data();
        const auto names = implot3d::particle_names(x.size());
        std::vector<implot3d::BodyMarker> hover_markers;
        hover_markers.reserve(x.size());
        implot3d::PlotWindow window;
        window.run([&] {
            if (!implot3d::begin_plot(options.title.empty() ? "Positions" : options.title.c_str(), options))
            {
                return;
            }
            implot3d::handle_legend_input();
            const auto marker = implot3d::marker_style(options);
            hover_markers.clear();
            if (options.points.empty() && count != 0)
            {
                ImPlot3D::PlotScatter("Particles", x.data(), y.data(), depth, count, marker);
                const auto* item = ImPlot3D::GetCurrentPlot()->Items.GetItem("Particles");
                if (item && item->Show)
                {
                    for (std::size_t i = 0; i < x.size(); ++i)
                    {
                        hover_markers.push_back({names[i], {}, {x[i], y[i], depth[i]}});
                    }
                }
            }

            for (std::size_t i = 0; i < options.points.size(); ++i)
            {
                const auto& point = options.points[i];
                auto styled = marker;
                if (point.color)
                {
                    const auto& [r, g, b] = *point.color;
                    styled.MarkerLineColor = ImVec4(r, g, b, 1);
                    styled.MarkerFillColor = ImVec4(r, g, b, options.filled ? 1.0f : 0.0f);
                }
                auto label = point.legend_label.empty() ? point.label : point.legend_label;
                if (label.empty())
                {
                    label = names[i];
                }
                label += "###particle" + std::to_string(i);
                ImPlot3D::PlotScatter(label.c_str(), &x[i], &y[i], &depth[i], 1, styled);
                const auto* item = ImPlot3D::GetCurrentPlot()->Items.GetItem(label.c_str());
                if (item && item->Show)
                {
                    if (!point.label.empty() && std::isfinite(x[i]) && std::isfinite(y[i]) && std::isfinite(depth[i]))
                    {
                        ImPlot3D::PlotText(point.label.c_str(), x[i], y[i], depth[i], 0, ImVec2(0, -options.marker_size));
                    }
                    const auto& name = point.label.empty() ? (point.legend_label.empty() ? names[i] : point.legend_label)
                                                           : point.label;
                    hover_markers.push_back({name, point.tooltip, {x[i], y[i], depth[i]}});
                }
            }
            implot3d::show_body_hover(hover_markers, options);
            ImPlot3D::EndPlot();
        });
    }
}
