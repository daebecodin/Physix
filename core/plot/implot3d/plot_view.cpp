#include "plot_view.h"
#include <implot3d_internal.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace Physix::Plot::detail::implot3d
{
    namespace
    {
        void setup_axis_labels(const Options& options)
        {
            const bool flat = options.dimension == Dimension::TwoD;
            const ImPlot3DAxisFlags flags = options.show_axis_labels ? ImPlot3DAxisFlags_None
                                                                    : ImPlot3DAxisFlags_NoLabel;
            const ImPlot3DAxisFlags z_flags = flat ? ImPlot3DAxisFlags_NoDecorations | ImPlot3DAxisFlags_NoTickMarks
                                                  : flags;
            ImPlot3D::SetupAxes(options.x_label.c_str(), options.y_label.c_str(),
                                flat ? "" : options.z_label.c_str(), flags, flags, z_flags);
        }
    }

    int plot_count(std::size_t count)
    {
        if (count > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        {
            throw std::length_error("Too many points in one ImPlot3D series.");
        }
        return static_cast<int>(count);
    }

    std::array<double, 2> view_angles(const Options& options)
    {
        if (options.dimension == Dimension::TwoD)
        {
            return {90.0, 0.0};
        }
        if (options.camera_offset)
        {
            const auto [x, y, z] = *options.camera_offset;
            constexpr double degrees = 180.0 / std::numbers::pi;
            if (x != 0.0f || y != 0.0f || z != 0.0f)
            {
                return {degrees * std::atan2(z, std::hypot(x, y)), degrees * std::atan2(y, x)};
            }
        }
        return {options.elevation, options.azimuth};
    }

    bool begin_plot(const char* title, const Options& options, bool equal_scale,
                    std::optional<bool> show_legend)
    {
        const bool flat = options.dimension == Dimension::TwoD;
        ImPlot3DFlags flags = equal_scale ? ImPlot3DFlags_Equal : ImPlot3DFlags_None;
        if (flat)
        {
            flags |= ImPlot3DFlags_NoRotate;
        }
        if (!show_legend.value_or(options.show_legend))
        {
            flags |= ImPlot3DFlags_NoLegend;
        }
        if (!ImPlot3D::BeginPlot(title, ImVec2(-1, -1), flags))
        {
            return false;
        }

        setup_axis_labels(options);
        const auto [elevation, azimuth] = view_angles(options);
        ImPlot3D::SetupBoxInitialRotation(elevation, azimuth);
        ImPlot3D::SetupBoxRotation(elevation, azimuth, false,
                                   flat ? ImPlot3DCond_Always : ImPlot3DCond_Once);
        return true;
    }

    void handle_legend_input()
    {
        auto& plot = *ImPlot3D::GetCurrentPlot();
        if ((plot.Flags & ImPlot3DFlags_NoLegend) || plot.Held ||
            !plot.Items.Legend.RectClamped.Contains(ImGui::GetMousePos()))
        {
            return;
        }

        // Plot setup handles input before the legend is drawn. Let the legend own clicks in its area.
        const auto flags = plot.Flags;
        plot.Flags |= ImPlot3DFlags_NoInputs;
        ImPlot3D::SetupLock();
        plot.Flags = flags;
    }

    ImPlot3DSpec marker_style(const Options& options)
    {
        ImPlot3DSpec marker;
        marker.Marker = ImPlot3DMarker_Circle;
        marker.MarkerSize = options.marker_size;
        if (!options.filled)
        {
            marker.MarkerFillColor = ImVec4(0, 0, 0, 0);
        }
        return marker;
    }

    std::vector<std::string> particle_names(std::size_t count)
    {
        std::vector<std::string> names;
        names.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            names.push_back("Particle " + std::to_string(i + 1));
        }
        return names;
    }

    void show_body_hover(std::span<const BodyMarker> markers, const Options& options,
                         std::optional<double> time)
    {
        auto* plot = ImPlot3D::GetCurrentPlot();
        const auto mouse = ImGui::GetMousePos();
        if (!plot->Hovered || plot->Held || plot->Items.Legend.Hovered)
        {
            return;
        }

        const auto lower = plot->RangeMin();
        const auto upper = plot->RangeMax();
        const BodyMarker* closest = nullptr;
        ImVec2 closest_pixel;
        const float radius = std::max(8.0f, options.marker_size + 3.0f);
        float nearest = radius * radius;
        for (const auto& marker : markers)
        {
            const auto [x, y, z] = marker.position;
            if (!(x >= lower.x && x <= upper.x && y >= lower.y && y <= upper.y &&
                  z >= lower.z && z <= upper.z))
            {
                continue;
            }
            const auto point = ImPlot3D::PlotToPixels(marker.position);
            const float dx = mouse.x - point.x;
            const float dy = mouse.y - point.y;
            const float squared_distance = dx * dx + dy * dy;
            if (squared_distance < nearest)
            {
                nearest = squared_distance;
                closest = &marker;
                closest_pixel = point;
            }
        }
        if (!closest)
        {
            return;
        }
        ImPlot3D::GetPlotDrawList()->AddCircle(closest_pixel, radius, IM_COL32(255, 224, 132, 255), 0, 1.5f);
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(closest->name.data(), closest->name.data() + closest->name.size());
        if (!closest->details.empty())
        {
            ImGui::TextUnformatted(closest->details.data(), closest->details.data() + closest->details.size());
        }
        const auto [x, y, z] = closest->position;
        ImGui::Text("x %.8g   y %.8g", x, y);
        if (options.dimension == Dimension::ThreeD)
        {
            ImGui::Text("z %.8g", z);
        }
        if (time)
        {
            ImGui::Text("Simulation time %.8g", *time);
        }
        ImGui::EndTooltip();
    }
}
