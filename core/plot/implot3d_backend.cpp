#include "plot/plot_backends.h"
#include "math/energy.h"
#include "system/simulation.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <implot3d.h>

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

        bool begin_plot(const char* title, const Options& options, bool equal_scale = true)
        {
            const bool flat = options.dimension == Dimension::TwoD;
            ImPlot3DFlags flags = equal_scale ? ImPlot3DFlags_Equal : ImPlot3DFlags_None;
            if (flat)
                flags |= ImPlot3DFlags_NoRotate;
            if (!options.show_legend)
                flags |= ImPlot3DFlags_NoLegend;
            if (!ImPlot3D::BeginPlot(title, ImVec2(-1, -1), flags))
                return false;

            ImPlot3D::SetupAxes(options.x_label.c_str(), options.y_label.c_str(),
                                flat ? "" : options.z_label.c_str(), 0, 0,
                                flat ? ImPlot3DAxisFlags_NoDecorations | ImPlot3DAxisFlags_NoTickMarks : 0);
            double elevation = flat ? 90.0 : options.elevation;
            double azimuth = flat ? 0.0 : options.azimuth;
            if (!flat && options.camera_offset)
            {
                const auto [x, y, z] = *options.camera_offset;
                constexpr double degrees = 180.0 / std::numbers::pi;
                if (x != 0.0f || y != 0.0f || z != 0.0f)
                {
                    elevation = degrees * std::atan2(z, std::hypot(x, y));
                    azimuth = degrees * std::atan2(y, x);
                }
            }
            ImPlot3D::SetupBoxInitialRotation(elevation, azimuth);
            ImPlot3D::SetupBoxRotation(elevation, azimuth, false,
                                       flat ? ImPlot3DCond_Always : ImPlot3DCond_Once);
            return true;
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

        void draw_paths(const char* title, const std::vector<Trajectory>& paths,
                        const Options& options, const std::vector<double>& zeros)
        {
            if (!begin_plot(title, options))
                return;
            const auto marker = marker_style(options);
            ImPlot3DSpec line;
            line.Marker = ImPlot3DMarker_None;
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                const auto& [x, y, z] = paths[i];
                if (x.empty())
                    continue;
                const auto label = "Body " + std::to_string(i + 1);
                const auto* depth = options.dimension == Dimension::TwoD ? zeros.data() : z.data();
                ImPlot3D::PlotLine(label.c_str(), x.data(), y.data(), depth, plot_count(x.size()), line);
                ImPlot3D::PlotScatter(label.c_str(), &x.back(), &y.back(), depth + x.size() - 1, 1, marker);
            }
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
        PlotWindow window;
        window.run([&] {
            if (!begin_plot(options.title.empty() ? "Positions" : options.title.c_str(), options))
                return;
            const auto marker = marker_style(options);
            if (options.points.empty() && count != 0)
                ImPlot3D::PlotScatter("Particles", x.data(), y.data(), depth, count, marker);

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
                    label = "Particle " + std::to_string(i + 1);
                label += "###particle" + std::to_string(i);
                ImPlot3D::PlotScatter(label.c_str(), &x[i], &y[i], &depth[i], 1, styled);
                if (!point.label.empty() && std::isfinite(x[i]) && std::isfinite(y[i]) && std::isfinite(depth[i]))
                    ImPlot3D::PlotText(point.label.c_str(), x[i], y[i], depth[i], 0, ImVec2(0, -options.marker_size));
            }
            ImPlot3D::EndPlot();
        });
    }

    void implot3d_trajectories(std::span<const std::string_view> names,
                              std::span<const std::vector<Trajectory>> path_sets, const Options& options,
                              std::span<const PositionHistory> runs)
    {
        if (path_sets.empty())
            return;

        std::size_t zero_count = 0;
        for (const auto& paths : path_sets)
            for (const auto& path : paths)
            {
                plot_count(path.x.size());
                if (options.dimension == Dimension::TwoD)
                    zero_count = std::max(zero_count, path.x.size());
            }

        std::vector<std::vector<double>> errors;
        errors.reserve(runs.size());
        for (const auto& run : runs)
        {
            plot_count(run.times.size());
            zero_count = std::max(zero_count, run.times.size());
            auto& series = errors.emplace_back();
            series.reserve(run.energies.size());
            for (double value : run.energies)
                series.push_back(math::compute_relative_evergy_error(value, run.energies.front()));
        }
        const std::vector<double> zeros(zero_count, 0.0);
        Options energy;
        energy.x_label = "Time";
        energy.y_label = "Relative energy error";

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
                    draw_paths(title.c_str(), path_sets[i], options, zeros);
                    ImGui::EndTabItem();
                }
                if (!runs.empty())
                {
                    const auto energy_tab = name + " energy###energy" + std::to_string(i);
                    if (ImGui::BeginTabItem(energy_tab.c_str()))
                    {
                        if (begin_plot("Relative energy error", energy, false))
                        {
                            ImPlot3D::PlotLine("Energy error", runs[i].times.data(), errors[i].data(),
                                               zeros.data(), plot_count(errors[i].size()));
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
            ImPlot3D::PlotScatter("Particles", x.data(), y.data(), flat ? zeros.data() : z.data(),
                                  plot_count(x.size()), marker);
            ImPlot3D::EndPlot();
        });
    }

    void implot3d_performance(std::span<const PerformanceCurve> curves)
    {
        std::size_t max_samples = 0;
        for (const auto& curve : curves)
        {
            plot_count(curve.energy_errors.size());
            max_samples = std::max(max_samples, curve.energy_errors.size());
        }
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
            for (const auto& [name, errors, runtimes] : curves)
                ImPlot3D::PlotLine(name.c_str(), errors.data(), runtimes.data(), zeros.data(),
                                  plot_count(errors.size()), marker);
            ImPlot3D::EndPlot();
        });
    }
}
