#include "implot3d_backend.h"
#include "plot_view.h"
#include "plot_window.h"
#include "sampling.h"
#include "math/energy.h"
#include "system/simulation.h"
#include <implot3d_internal.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Physix::Plot::detail
{
    namespace
    {
        constexpr std::size_t max_display_samples = 4096;

        constexpr std::size_t evenly_spaced_index(std::size_t index, std::size_t source_count,
                                                 std::size_t sample_count)
        {
            return sample_count == 1 ? 0 : index * (source_count - 1) / (sample_count - 1);
        }

        static_assert(evenly_spaced_index(0, 10, 1) == 0);
        static_assert(evenly_spaced_index(2, 10, 3) == 9);

        struct OrbitView
        {
            std::vector<Trajectory> display_paths;
            std::vector<std::string> labels;
            std::vector<implot3d::BodyMarker> markers;
            std::span<const double> times;
            std::size_t sample_count {};
            double progress = 1.0;
            bool playing {};
            bool legend = true;
            int legend_location = 1;
            bool horizontal {};
            bool legend_buttons = true;
            bool legend_highlight = true;
            std::array<double, 2> rotation {};
        };

        OrbitView prepare_orbit_view(const std::vector<Trajectory>& paths, const Options& options,
                                     std::span<const double> times)
        {
            OrbitView view;
            view.legend = options.show_legend;
            view.rotation = implot3d::view_angles(options);
            if (std::ranges::all_of(times, [](double time) { return std::isfinite(time); }) &&
                std::ranges::is_sorted(times))
            {
                view.times = times;
            }
            view.display_paths.reserve(paths.size());
            view.labels.reserve(paths.size());
            view.markers.reserve(paths.size());

            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                const auto& [x, y, z] = paths[i];
                view.sample_count = std::max(view.sample_count, x.size());
                const PointStyle* style = i < options.points.size() ? &options.points[i] : nullptr;
                const auto name = style && !style->legend_label.empty() ? style->legend_label
                    : style && !style->label.empty() ? style->label : "Body " + std::to_string(i + 1);
                view.labels.push_back(name + "###body" + std::to_string(i));
                auto& visible = view.display_paths.emplace_back();
                const std::size_t count = std::min(x.size(), max_display_samples);
                visible.x.reserve(count);
                visible.y.reserve(count);
                visible.z.reserve(count);
                for (std::size_t j = 0; j < count; ++j)
                {
                    const auto index = evenly_spaced_index(j, x.size(), count);
                    visible.x.push_back(x[index]);
                    visible.y.push_back(y[index]);
                    visible.z.push_back(options.dimension == Dimension::ThreeD ? z[index] : 0.0);
                }
            }
            return view;
        }

        void playback_controls(OrbitView& view)
        {
            if (view.sample_count <= 1)
            {
                return;
            }
            if (ImGui::Button(view.playing ? "Pause" : "Play"))
            {
                if (!view.playing && view.progress == 1.0)
                {
                    view.progress = 0.0;
                }
                view.playing = !view.playing;
            }
            if (view.playing)
            {
                constexpr double playback_seconds = 8.0;
                view.progress = std::min(1.0, view.progress + ImGui::GetIO().DeltaTime / playback_seconds);
                view.playing = view.progress < 1.0;
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(220.0f);
            float percent = static_cast<float>(view.progress * 100.0);
            if (ImGui::SliderFloat("Playback", &percent, 0.0f, 100.0f, "%.0f%%"))
            {
                view.progress = percent / 100.0;
            }
            ImGui::SameLine();
        }

        bool view_controls(OrbitView& view, const Options& options)
        {
            if (ImGui::Button("View options"))
            {
                ImGui::OpenPopup("View options");
            }

            bool rotate = false;
            if (ImGui::BeginPopup("View options"))
            {
                ImGui::Checkbox("Body legend", &view.legend);
                if (view.legend)
                {
                    constexpr const char* corners[] {"Top left", "Top right", "Bottom left", "Bottom right"};
                    ImGui::Combo("Legend position", &view.legend_location, corners, 4);
                    ImGui::Checkbox("Horizontal legend", &view.horizontal);
                    ImGui::Checkbox("Click legend entries to show or hide bodies", &view.legend_buttons);
                    ImGui::Checkbox("Highlight bodies on hover", &view.legend_highlight);
                }
                if (options.dimension == Dimension::ThreeD)
                {
                    float elevation = static_cast<float>(view.rotation[0]);
                    float azimuth = static_cast<float>(view.rotation[1]);
                    rotate = ImGui::SliderFloat("Elevation", &elevation, -90, 90, "%.0f deg");
                    rotate |= ImGui::SliderFloat("Azimuth", &azimuth, -180, 180, "%.0f deg");
                    if (rotate)
                    {
                        view.rotation = {elevation, azimuth};
                    }
                    if (ImGui::Button("Reset rotation"))
                    {
                        rotate = true;
                        view.rotation = implot3d::view_angles(options);
                    }
                    ImGui::TextUnformatted("Hold a secondary click and drag inside the plot.");
                }
                ImGui::EndPopup();
            }
            return rotate;
        }

        void setup_orbit_legend(const OrbitView& view)
        {
            constexpr ImPlot3DLocation corners[] {ImPlot3DLocation_NorthWest, ImPlot3DLocation_NorthEast,
                                                   ImPlot3DLocation_SouthWest, ImPlot3DLocation_SouthEast};
            ImPlot3DLegendFlags flags = ImPlot3DLegendFlags_None;
            if (view.horizontal)
            {
                flags |= ImPlot3DLegendFlags_Horizontal;
            }
            if (!view.legend_buttons)
            {
                flags |= ImPlot3DLegendFlags_NoButtons;
            }
            if (!view.legend_highlight)
            {
                flags |= ImPlot3DLegendFlags_NoHighlightItem;
            }
            ImPlot3D::SetupLegend(corners[view.legend_location], flags);
        }

        void draw_paths(const char* title, const std::vector<Trajectory>& paths,
                        const Options& options, OrbitView& view)
        {
            playback_controls(view);
            const bool rotate = view_controls(view, options);
            if (!implot3d::begin_plot(title, options, true, view.legend))
            {
                return;
            }
            if (rotate)
            {
                ImPlot3D::SetupBoxRotation(view.rotation[0], view.rotation[1], false, ImPlot3DCond_Always);
                // Apply the sliders once, then let the mouse rotate the box again.
                ImPlot3D::GetCurrentPlot()->RotationCond = ImPlot3DCond_Once;
            }
            if (view.legend)
            {
                setup_orbit_legend(view);
            }

            implot3d::handle_legend_input();
            const bool timed = !view.times.empty();
            const double time = timed ? std::lerp(view.times.front(), view.times.back(), view.progress) : 0.0;
            const std::size_t frame = timed ? implot3d::frame_at_or_before(view.times, time) : 0;
            auto marker = implot3d::marker_style(options);
            ImPlot3DSpec line;
            line.Marker = ImPlot3DMarker_None;
            view.markers.clear();
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                const auto& path = paths[i];
                if (path.x.empty())
                {
                    continue;
                }
                const auto& display = view.display_paths[i];
                const auto& label = view.labels[i];
                const std::size_t last = path.x.size() - 1;
                const auto index = timed ? std::min(frame, last) : static_cast<std::size_t>(view.progress * last);
                const double z = options.dimension == Dimension::ThreeD ? path.z[index] : 0.0;
                ImPlot3D::PlotLine(label.c_str(), display.x.data(), display.y.data(), display.z.data(),
                                   implot3d::plot_count(display.x.size()), line);
                ImPlot3D::PlotScatter(label.c_str(), &path.x[index], &path.y[index], &z, 1, marker);
                const auto* item = ImPlot3D::GetCurrentPlot()->Items.GetItem(label.c_str());
                if (item && item->Show)
                {
                    const auto details = i < options.points.size() ? std::string_view(options.points[i].tooltip)
                                                                  : std::string_view {};
                    view.markers.push_back({std::string_view(label).substr(0, label.find("###")), details,
                                            {path.x[index], path.y[index], z}});
                }
            }
            implot3d::show_body_hover(view.markers, options, timed ? std::optional(view.times[frame]) : std::nullopt);
            ImPlot3D::EndPlot();
        }
    }

    void ImPlot3DBackend::trajectory(std::string_view name, const std::vector<Trajectory>& paths,
                                      const Options& options, bool wait) const
    {
        if (!wait)
        {
            throw std::invalid_argument("Use the grouped plot overload to display multiple ImPlot3D plots together.");
        }
        trajectories({&name, 1}, {&paths, 1}, options, {});
    }

    void ImPlot3DBackend::trajectories(std::span<const std::string_view> names,
                                       std::span<const std::vector<Trajectory>> path_sets, const Options& options,
                                       std::span<const PositionHistory> runs) const
    {
        if (path_sets.empty())
        {
            return;
        }

        std::vector<OrbitView> views;
        views.reserve(path_sets.size());
        for (std::size_t i = 0; i < path_sets.size(); ++i)
        {
            const auto times = runs.empty() ? std::span<const double>() : std::span<const double>(runs[i].times);
            views.push_back(prepare_orbit_view(path_sets[i], options, times));
        }

        std::vector<Trajectory> errors;
        errors.reserve(runs.size());
        for (const auto& run : runs)
        {
            auto& series = errors.emplace_back();
            const auto count = std::min(run.times.size(), max_display_samples);
            series.x.reserve(count);
            series.y.reserve(count);
            series.z.resize(count);
            for (std::size_t j = 0; j < count; ++j)
            {
                const auto index = evenly_spaced_index(j, run.times.size(), count);
                series.x.push_back(run.times[index]);
                series.y.push_back(math::compute_relative_evergy_error(run.energies[index], run.energies.front()));
            }
        }
        const Options energy {.x_label = "Time", .y_label = "Relative energy error",
                              .show_axis_labels = options.show_axis_labels};

        implot3d::PlotWindow window;
        window.run([&] {
            if (!ImGui::BeginTabBar("Runs"))
            {
                return;
            }
            for (std::size_t i = 0; i < path_sets.size(); ++i)
            {
                const std::string name(names[i]);
                const auto tab = name + "###run" + std::to_string(i);
                const auto title = options.title.empty() ? name : options.title;
                if (ImGui::BeginTabItem(tab.c_str()))
                {
                    draw_paths(title.c_str(), path_sets[i], options, views[i]);
                    ImGui::EndTabItem();
                }
                if (!runs.empty())
                {
                    const auto energy_tab = name + " energy###energy" + std::to_string(i);
                    if (ImGui::BeginTabItem(energy_tab.c_str()))
                    {
                        if (implot3d::begin_plot("Relative energy error", energy, false))
                        {
                            const auto& [time, error, depth] = errors[i];
                            ImPlot3D::PlotLine("Energy error", time.data(), error.data(), depth.data(),
                                               implot3d::plot_count(error.size()));
                            ImPlot3D::EndPlot();
                        }
                        ImGui::EndTabItem();
                    }
                }
            }
            ImGui::EndTabBar();
        });
    }
}
