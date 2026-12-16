#include "implot3d_backend.h"
#include "math/energy.h"
#include "system/simulation.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <implot3d.h>
#include <implot3d_internal.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace Physix::Plot::detail
{
    namespace
    {
        constexpr std::size_t max_display_samples = 4096;

        class PlotWindow
        {
        public:
            PlotWindow()
            {
                if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                    throw std::runtime_error(SDL_GetError());

                try
                {
                    if (!SDL_CreateWindowAndRenderer("Physix plots", 960, 720,
                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window_, &renderer_))
                        throw std::runtime_error(SDL_GetError());
                    SDL_SetRenderVSync(renderer_, 1);

                    imgui_ = ImGui::CreateContext();
                    ImGui::SetCurrentContext(imgui_);
                    ImGui::GetIO().IniFilename = nullptr;
                    ImGui::StyleColorsDark();
                    implot_ = ImPlot3D::CreateContext();
                    ImPlot3D::SetCurrentContext(implot_);
                    platform_ready_ = ImGui_ImplSDL3_InitForSDLRenderer(window_, renderer_);
                    renderer_ready_ = platform_ready_ && ImGui_ImplSDLRenderer3_Init(renderer_);
                    if (!renderer_ready_)
                        throw std::runtime_error("Could not initialize Dear ImGui for SDL3 plots.");
                }
                catch (...)
                {
                    shutdown();
                    throw;
                }
            }

            ~PlotWindow() { shutdown(); }
            PlotWindow(const PlotWindow&) = delete;
            PlotWindow& operator=(const PlotWindow&) = delete;

            template <class Draw>
            void run(const Draw& draw)
            {
                const auto window_id = SDL_GetWindowID(window_);
                for (;;)
                {
                    SDL_Event event;
                    while (SDL_PollEvent(&event))
                    {
                        if (event.type == SDL_EVENT_QUIT ||
                            (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window_id))
                            return;
                        ImGui_ImplSDL3_ProcessEvent(&event);
                    }
                    if (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED)
                    {
                        SDL_Delay(16);
                        continue;
                    }
                    ImGui_ImplSDLRenderer3_NewFrame();
                    ImGui_ImplSDL3_NewFrame();
                    ImGui::NewFrame();
                    const ImGuiViewport* viewport = ImGui::GetMainViewport();
                    ImGui::SetNextWindowPos(viewport->WorkPos);
                    ImGui::SetNextWindowSize(viewport->WorkSize);
                    if (ImGui::Begin("Physix plots", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove))
                        draw();
                    ImGui::End();
                    ImGui::Render();

                    const auto scale = ImGui::GetIO().DisplayFramebufferScale;
                    SDL_SetRenderScale(renderer_, scale.x, scale.y);
                    SDL_SetRenderDrawColor(renderer_, 15, 20, 29, 255);
                    SDL_RenderClear(renderer_);
                    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
                    if (!SDL_RenderPresent(renderer_))
                        throw std::runtime_error(SDL_GetError());
                }
            }

        private:
            void shutdown()
            {
                if (renderer_ready_)
                    ImGui_ImplSDLRenderer3_Shutdown();
                if (platform_ready_)
                    ImGui_ImplSDL3_Shutdown();
                if (implot_)
                    ImPlot3D::DestroyContext(implot_);
                if (imgui_)
                    ImGui::DestroyContext(imgui_);
                ImPlot3D::SetCurrentContext(previous_implot_);
                ImGui::SetCurrentContext(previous_imgui_);
                if (renderer_)
                    SDL_DestroyRenderer(renderer_);
                if (window_)
                    SDL_DestroyWindow(window_);
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
            }

            ImGuiContext* previous_imgui_ = ImGui::GetCurrentContext();
            ImPlot3DContext* previous_implot_ = ImPlot3D::GetCurrentContext();
            ImGuiContext* imgui_ {};
            ImPlot3DContext* implot_ {};
            SDL_Window* window_ {};
            SDL_Renderer* renderer_ {};
            bool platform_ready_ {};
            bool renderer_ready_ {};
        };

        int plot_count(std::size_t count)
        {
            if (count > static_cast<std::size_t>(std::numeric_limits<int>::max()))
                throw std::length_error("Too many points in one ImPlot3D series.");
            return static_cast<int>(count);
        }

        std::array<double, 2> view_angles(const Options& options)
        {
            if (options.dimension == Dimension::TwoD)
                return {90.0, 0.0};
            if (options.camera_offset)
            {
                const auto [x, y, z] = *options.camera_offset;
                constexpr double degrees = 180.0 / std::numbers::pi;
                if (x != 0.0f || y != 0.0f || z != 0.0f)
                    return {degrees * std::atan2(z, std::hypot(x, y)), degrees * std::atan2(y, x)};
            }
            return {options.elevation, options.azimuth};
        }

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

        bool begin_plot(const char* title, const Options& options, bool equal_scale = true,
                        std::optional<bool> show_legend = {})
        {
            const bool flat = options.dimension == Dimension::TwoD;
            ImPlot3DFlags flags = equal_scale ? ImPlot3DFlags_Equal : ImPlot3DFlags_None;
            if (flat)
                flags |= ImPlot3DFlags_NoRotate;
            if (!show_legend.value_or(options.show_legend))
                flags |= ImPlot3DFlags_NoLegend;
            if (!ImPlot3D::BeginPlot(title, ImVec2(-1, -1), flags))
                return false;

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
                return;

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
                marker.MarkerFillColor = ImVec4(0, 0, 0, 0);
            return marker;
        }

        struct BodyMarker
        {
            std::string_view name;
            std::string_view details;
            ImPlot3DPoint position;
        };

        std::vector<std::string> particle_names(std::size_t count)
        {
            std::vector<std::string> names;
            names.reserve(count);
            for (std::size_t i = 0; i < count; ++i)
                names.push_back("Particle " + std::to_string(i + 1));
            return names;
        }

        void show_body_hover(std::span<const BodyMarker> markers, const Options& options,
                             std::optional<double> time = {})
        {
            auto* plot = ImPlot3D::GetCurrentPlot();
            const auto mouse = ImGui::GetMousePos();
            if (!plot->Hovered || plot->Held || plot->Items.Legend.Hovered)
                return;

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
                    continue;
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
                return;
            ImPlot3D::GetPlotDrawList()->AddCircle(closest_pixel, radius, IM_COL32(255, 224, 132, 255), 0, 1.5f);
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(closest->name.data(), closest->name.data() + closest->name.size());
            if (!closest->details.empty())
                ImGui::TextUnformatted(closest->details.data(), closest->details.data() + closest->details.size());
            const auto [x, y, z] = closest->position;
            ImGui::Text("x %.8g   y %.8g", x, y);
            if (options.dimension == Dimension::ThreeD)
                ImGui::Text("z %.8g", z);
            if (time)
                ImGui::Text("Simulation time %.8g", *time);
            ImGui::EndTooltip();
        }

        struct OrbitView
        {
            std::vector<Trajectory> display_paths;
            std::vector<std::string> labels;
            std::vector<BodyMarker> markers;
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
            view.rotation = view_angles(options);
            if (std::ranges::all_of(times, [](double time) { return std::isfinite(time); }) &&
                std::ranges::is_sorted(times))
                view.times = times;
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
                    const auto index = count == 1 ? 0 : j * (x.size() - 1) / (count - 1);
                    visible.x.push_back(x[index]);
                    visible.y.push_back(y[index]);
                    visible.z.push_back(options.dimension == Dimension::ThreeD ? z[index] : 0.0);
                }
            }
            return view;
        }

        bool orbit_controls(OrbitView& view, const Options& options)
        {
            if (view.sample_count > 1)
            {
                if (ImGui::Button(view.playing ? "Pause" : "Play"))
                {
                    if (!view.playing && view.progress == 1.0)
                        view.progress = 0.0;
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
                    view.progress = percent / 100.0;
                ImGui::SameLine();
            }
            if (ImGui::Button("View options"))
                ImGui::OpenPopup("View options");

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
                        view.rotation = {elevation, azimuth};
                    if (ImGui::Button("Reset rotation"))
                    {
                        rotate = true;
                        view.rotation = view_angles(options);
                    }
                    ImGui::TextUnformatted("Hold a secondary click and drag inside the plot.");
                }
                ImGui::EndPopup();
            }
            return rotate;
        }

        void draw_paths(const char* title, const std::vector<Trajectory>& paths,
                        const Options& options, OrbitView& view)
        {
            const bool rotate = orbit_controls(view, options);
            if (!begin_plot(title, options, true, view.legend))
                return;
            if (rotate)
            {
                ImPlot3D::SetupBoxRotation(view.rotation[0], view.rotation[1], false, ImPlot3DCond_Always);
                // Apply the sliders once, then let the mouse rotate the box again.
                ImPlot3D::GetCurrentPlot()->RotationCond = ImPlot3DCond_Once;
            }
            if (view.legend)
            {
                constexpr ImPlot3DLocation corners[] {ImPlot3DLocation_NorthWest, ImPlot3DLocation_NorthEast,
                                                       ImPlot3DLocation_SouthWest, ImPlot3DLocation_SouthEast};
                ImPlot3DLegendFlags flags = ImPlot3DLegendFlags_None;
                if (view.horizontal)
                    flags |= ImPlot3DLegendFlags_Horizontal;
                if (!view.legend_buttons)
                    flags |= ImPlot3DLegendFlags_NoButtons;
                if (!view.legend_highlight)
                    flags |= ImPlot3DLegendFlags_NoHighlightItem;
                ImPlot3D::SetupLegend(corners[view.legend_location], flags);
            }

            handle_legend_input();
            const bool timed = !view.times.empty();
            const double time = timed ? std::lerp(view.times.front(), view.times.back(), view.progress) : 0.0;
            const std::size_t frame = timed ? static_cast<std::size_t>(
                std::upper_bound(view.times.begin(), view.times.end(), time) - view.times.begin() - 1) : 0;
            auto marker = marker_style(options);
            ImPlot3DSpec line;
            line.Marker = ImPlot3DMarker_None;
            view.markers.clear();
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                const auto& path = paths[i];
                if (path.x.empty())
                    continue;
                const auto& display = view.display_paths[i];
                const auto& label = view.labels[i];
                const std::size_t last = path.x.size() - 1;
                const auto index = timed ? std::min(frame, last) : static_cast<std::size_t>(view.progress * last);
                const double z = options.dimension == Dimension::ThreeD ? path.z[index] : 0.0;
                ImPlot3D::PlotLine(label.c_str(), display.x.data(), display.y.data(), display.z.data(),
                                   plot_count(display.x.size()), line);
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
            show_body_hover(view.markers, options, timed ? std::optional(view.times[frame]) : std::nullopt);
            ImPlot3D::EndPlot();
        }
    }

    void implot3d_positions(const std::vector<double>& x, const std::vector<double>& y,
                            const std::vector<double>& z, const Options& options)
    {
        const int count = plot_count(x.size());
        const bool flat = options.dimension == Dimension::TwoD;
        const std::vector<double> zeros(flat ? x.size() : 0, 0.0);
        const auto* depth = flat ? zeros.data() : z.data();
        const auto names = particle_names(x.size());
        std::vector<BodyMarker> hover_markers;
        hover_markers.reserve(x.size());
        PlotWindow window;
        window.run([&] {
            if (!begin_plot(options.title.empty() ? "Positions" : options.title.c_str(), options))
                return;
            handle_legend_input();
            const auto marker = marker_style(options);
            hover_markers.clear();
            if (options.points.empty() && count != 0)
            {
                ImPlot3D::PlotScatter("Particles", x.data(), y.data(), depth, count, marker);
                const auto* item = ImPlot3D::GetCurrentPlot()->Items.GetItem("Particles");
                if (item && item->Show)
                    for (std::size_t i = 0; i < x.size(); ++i)
                        hover_markers.push_back({names[i], {}, {x[i], y[i], depth[i]}});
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
                    label = names[i];
                label += "###particle" + std::to_string(i);
                ImPlot3D::PlotScatter(label.c_str(), &x[i], &y[i], &depth[i], 1, styled);
                const auto* item = ImPlot3D::GetCurrentPlot()->Items.GetItem(label.c_str());
                if (item && item->Show)
                {
                    if (!point.label.empty() && std::isfinite(x[i]) && std::isfinite(y[i]) && std::isfinite(depth[i]))
                        ImPlot3D::PlotText(point.label.c_str(), x[i], y[i], depth[i], 0, ImVec2(0, -options.marker_size));
                    const auto& name = point.label.empty() ? (point.legend_label.empty() ? names[i] : point.legend_label)
                                                           : point.label;
                    hover_markers.push_back({name, point.tooltip, {x[i], y[i], depth[i]}});
                }
            }
            show_body_hover(hover_markers, options);
            ImPlot3D::EndPlot();
        });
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
            return;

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
                const auto index = count == 1 ? 0 : j * (run.times.size() - 1) / (count - 1);
                series.x.push_back(run.times[index]);
                series.y.push_back(math::compute_relative_evergy_error(run.energies[index], run.energies.front()));
            }
        }
        const Options energy {.x_label = "Time", .y_label = "Relative energy error",
                              .show_axis_labels = options.show_axis_labels};

        PlotWindow window;
        window.run([&] {
            if (!ImGui::BeginTabBar("Runs"))
                return;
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
                        if (begin_plot("Relative energy error", energy, false))
                        {
                            const auto& [time, error, depth] = errors[i];
                            ImPlot3D::PlotLine("Energy error", time.data(), error.data(), depth.data(),
                                               plot_count(error.size()));
                            ImPlot3D::EndPlot();
                        }
                        ImGui::EndTabItem();
                    }
                }
            }
            ImGui::EndTabBar();
        });
    }

    void implot3d_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                            double playback_seconds, const Options& options, const AnimationLimits& limits)
    {
        std::size_t max_particles = 0;
        for (const auto& frame : snapshots)
        {
            plot_count(frame.x.size());
            max_particles = std::max(max_particles, frame.x.size());
        }
        const bool flat = options.dimension == Dimension::TwoD;
        const std::vector<double> zeros(flat ? max_particles : 0, 0.0);
        const auto names = particle_names(max_particles);
        std::vector<BodyMarker> hover_markers;
        hover_markers.reserve(max_particles);
        const auto marker = marker_style(options);
        using Clock = std::chrono::steady_clock;
        std::optional<Clock::time_point> start;

        PlotWindow window;
        window.run([&] {
            if (!begin_plot(options.title.empty() ? "Particle playback" : options.title.c_str(), options))
                return;
            ImPlot3D::SetupAxesLimits(limits[0][0], limits[0][1], limits[1][0], limits[1][1],
                                      limits[2][0], limits[2][1], ImPlot3DCond_Once);

            const auto now = Clock::now();
            if (!start)
                start = now;
            const double elapsed = std::chrono::duration<double>(now - *start).count();
            const double fraction = std::clamp(elapsed / playback_seconds, 0.0, 1.0);
            const double time = std::lerp(times.front(), times.back(), fraction);
            const auto next = std::upper_bound(times.begin(), times.end(), time);
            const auto index = static_cast<std::size_t>(next - times.begin() - 1);
            const auto& [x, y, z] = snapshots[index];
            const auto* depth = flat ? zeros.data() : z.data();
            ImPlot3D::PlotScatter("Particles", x.data(), y.data(), depth, plot_count(x.size()), marker);
            hover_markers.clear();
            for (std::size_t i = 0; i < x.size(); ++i)
                hover_markers.push_back({names[i], {}, {x[i], y[i], depth[i]}});
            show_body_hover(hover_markers, options, times[index]);
            ImPlot3D::EndPlot();
        });
    }

    void implot3d_performance(std::span<const PerformanceCurve> curves)
    {
        std::size_t max_samples = 0;
        double min_error = std::numeric_limits<double>::infinity();
        double min_time = min_error;
        double max_error = 0.0;
        double max_time = 0.0;
        for (const auto& curve : curves)
        {
            plot_count(curve.energy_errors.size());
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
        const auto marker = marker_style(options);

        PlotWindow window;
        window.run([&] {
            if (!begin_plot("Integrator performance", options, false))
                return;
            ImPlot3D::SetupAxisScale(ImAxis3D_X, ImPlot3DScale_Log10);
            ImPlot3D::SetupAxisScale(ImAxis3D_Y, ImPlot3DScale_Log10);
            ImPlot3D::SetupAxesLimits(x[0], x[1], y[0], y[1], -1.0, 1.0, ImPlot3DCond_Once);
            handle_legend_input();
            for (const auto& [name, errors, runtimes] : curves)
                ImPlot3D::PlotLine(name.c_str(), errors.data(), runtimes.data(), zeros.data(),
                                  plot_count(errors.size()), marker);
            ImPlot3D::EndPlot();
        });
    }
}
