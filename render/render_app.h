#pragma once

#include "system.h"
#include "system/simulation_stepper.h"
#include "system_renderer.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace Physix::Render
{
    struct WindowOptions
    {
        int width = 960;
        int height = 640;
        SystemRenderOptions view {};
        std::optional<Camera2D> camera {};
    };

    struct SurfaceWindowOptions
    {
        int width = 960;
        int height = 640;
        SurfaceStyle surface;
        std::array<float, 4> background {0.025f, 0.04f, 0.075f, 1.0f};
        std::optional<Camera2D> camera;
        std::span<const Disc> markers; ///< Caller-owned solid markers drawn over the surface.
    };

    namespace detail
    {
        std::filesystem::path default_shader_directory();
    }

    /** @brief Runs the SDL event loop for one or more Physix windows on the main thread. */
    template <class Real = double>
    class RenderApp
    {
        public:
            explicit RenderApp(std::filesystem::path shaders = detail::default_shader_directory())
                : shaders_(std::move(shaders))
            {
                if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                {
                    throw std::runtime_error(SDL_GetError());
                }
            }

            ~RenderApp()
            {
                windows_.clear();
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
            }

            RenderApp(const RenderApp&) = delete;
            RenderApp& operator=(const RenderApp&) = delete;

            /** @brief Opens a new view. The caller's system must outlive the window. */
            SDL_WindowID open_window(const std::string& title, const System<Real>& system,
                                     WindowOptions options = {})
            {
                auto view = std::make_unique<Window>(create_window(title, options.width, options.height),
                                                     std::in_place_type<SystemView>, shaders_, system,
                                                     std::move(options.view));
                return register_window(std::move(view), options.camera);
            }

            SDL_WindowID open_window(const std::string&, const System<Real>&&, WindowOptions = {}) = delete;

            /** @brief Opens a surface view of caller-owned particles. Keep the span's storage alive and stable. */
            SDL_WindowID open_surface_window(const std::string& title, std::span<const Disc> particles,
                                             SurfaceWindowOptions options = {})
            {
                auto view = std::make_unique<Window>(create_window(title, options.width, options.height),
                                                     std::in_place_type<SurfaceView>, shaders_, particles, options);
                return register_window(std::move(view), options.camera);
            }

            /** @brief Closes a single view. Closing an already closed view has no effect. */
            void close_window(SDL_WindowID id)
            {
                std::erase_if(windows_, [id](const auto& view) { return SDL_GetWindowID(view->window.get()) == id; });
            }

            /** @brief Resamples a view after changes that did not advance its system clock. */
            void refresh(SDL_WindowID id)
            {
                if (Window* view = find_window(id))
                {
                    if (auto* system = std::get_if<SystemView>(&view->content))
                    {
                        system->sample();
                    }
                }
            }

            /** @brief Calls update once per loop with elapsed wall seconds, then draws every open view. */
            void run(const std::function<void(double)>& update = {})
            {
                auto previous = SDL_GetTicksNS();
                bool paused = false;
                while (!windows_.empty())
                {
                    SDL_Event event {};
                    while (SDL_PollEvent(&event))
                    {
                        if (event.type == SDL_EVENT_QUIT)
                        {
                            windows_.clear();
                            return;
                        }
                        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                        {
                            close_window(event.window.windowID);
                        }
                        if (event.type == SDL_EVENT_KEY_DOWN)
                        {
                            if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                            {
                                close_window(event.key.windowID);
                            }
                            if (Window* view = find_window(event.key.windowID))
                            {
                                if (event.key.scancode == SDL_SCANCODE_F)
                                {
                                    fit(*view);
                                }
                                if (event.key.scancode == SDL_SCANCODE_SPACE && !event.key.repeat)
                                {
                                    paused = !paused;
                                }
                            }
                        }
                        if (event.type == SDL_EVENT_MOUSE_WHEEL)
                        {
                            if (Window* view = find_window(event.wheel.windowID))
                            {
                                const double wheel = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED
                                    ? -event.wheel.y : event.wheel.y;
                                zoom(view->camera, 0.12 * wheel);
                            }
                        }
                    }

                    if (windows_.empty())
                    {
                        return;
                    }

                    const auto now = SDL_GetTicksNS();
                    const double dt = std::min(static_cast<double>(now - previous) / SDL_NS_PER_SECOND, 0.05);
                    previous = now;
                    if (!paused && update)
                    {
                        update(dt);
                    }

                    SDL_Window* focused = SDL_GetKeyboardFocus();
                    for (const auto& view : windows_)
                    {
                        if (view->window.get() == focused)
                        {
                            update_camera(view->camera, dt);
                        }
                        if (!(SDL_GetWindowFlags(view->window.get()) & SDL_WINDOW_MINIMIZED))
                        {
                            std::visit([&](auto& content) { content.draw(view->camera); }, view->content);
                        }
                    }
                    SDL_Delay(1);
                }
            }

        private:
            using WindowPtr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;

            struct SystemView
            {
                const System<Real>& system;
                SystemRenderer<Real> renderer;
                Real sample_time;
                std::size_t sample_size;

                SystemView(SDL_Window& window, const std::filesystem::path& shaders, const System<Real>& source,
                           SystemRenderOptions options)
                    : system(source), renderer(typename SystemRenderer<Real>::Builder(window, shaders, system)
                                   .options(std::move(options)).build()),
                      sample_time(system.time()), sample_size(system.size()) {}

                void sample()
                {
                    renderer.refresh();
                    sample_time = system.time();
                    sample_size = system.size();
                }

                void draw(const Camera2D& camera)
                {
                    if (sample_time != system.time() || sample_size != system.size())
                    {
                        sample();
                    }
                    renderer.draw(camera);
                }

                std::optional<Camera2D> fit_camera(int width, int height) const
                {
                    return renderer.fit_camera(width, height);
                }
            };

            struct SurfaceView
            {
                std::span<const Disc> particles;
                std::span<const Disc> markers;
                SurfaceStyle surface;
                std::array<float, 4> background;
                DiscRenderer renderer;

                SurfaceView(SDL_Window& window, const std::filesystem::path& shaders,
                            std::span<const Disc> source, const SurfaceWindowOptions& options)
                    : particles(source), markers(options.markers), surface(options.surface), background(options.background),
                      renderer(window, shaders) {}

                void draw(const Camera2D& camera)
                {
                    renderer.draw_surface(particles, camera, surface, background, markers);
                }

                std::optional<Camera2D> fit_camera(int width, int height) const
                {
                    return Physix::Render::fit_camera(particles, width, height);
                }
            };

            struct Window
            {
                WindowPtr window;
                std::variant<SystemView, SurfaceView> content;
                Camera2D camera;

                template <class View, class... Args>
                Window(WindowPtr handle, std::in_place_type_t<View> type, Args&&... args)
                    : window(std::move(handle)), content(type, *window, std::forward<Args>(args)...) {}
            };

            static WindowPtr create_window(const std::string& title, int width, int height)
            {
                WindowPtr window(SDL_CreateWindow(title.c_str(), width, height,
                                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY),
                                 SDL_DestroyWindow);
                if (!window)
                {
                    throw std::runtime_error(SDL_GetError());
                }
                return window;
            }

            SDL_WindowID register_window(std::unique_ptr<Window> view, std::optional<Camera2D> camera = std::nullopt)
            {
                const SDL_WindowID id = SDL_GetWindowID(view->window.get());
                if (camera)
                {
                    view->camera = *camera;
                }
                else
                {
                    fit(*view);
                }
                windows_.push_back(std::move(view));
                return id;
            }

            Window* find_window(SDL_WindowID id) const
            {
                for (const auto& view : windows_)
                {
                    if (SDL_GetWindowID(view->window.get()) == id)
                    {
                        return view.get();
                    }
                }
                return nullptr;
            }

            static void fit(Window& view)
            {
                int width {}, height {};
                if (!SDL_GetWindowSizeInPixels(view.window.get(), &width, &height))
                {
                    return;
                }
                const auto camera = std::visit([&](const auto& content) { return content.fit_camera(width, height); },
                                               view.content);
                if (camera)
                {
                    view.camera = *camera;
                    zoom(view.camera, 0.0);
                }
            }

            static void zoom(Camera2D& camera, double amount)
            {
                camera.zoom = std::clamp(camera.zoom * std::exp(amount), 0.001, 100'000.0);
            }

            static void update_camera(Camera2D& camera, double dt)
            {
                const bool* keys = SDL_GetKeyboardState(nullptr);
                const int horizontal = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
                const int vertical = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
                const int zoom_in = keys[SDL_SCANCODE_EQUALS] || keys[SDL_SCANCODE_KP_PLUS];
                const int zoom_out = keys[SDL_SCANCODE_MINUS] || keys[SDL_SCANCODE_KP_MINUS];
                zoom(camera, (zoom_in - zoom_out) * 1.8 * dt);
                const double direction_scale = std::max(1.0, std::hypot(horizontal, vertical));
                const double distance = 360.0 * dt / (camera.zoom * direction_scale);
                camera.x += horizontal * distance;
                camera.y += vertical * distance;
            }

            std::filesystem::path shaders_;
            std::vector<std::unique_ptr<Window>> windows_;
    };

    /**
     * @brief Displays a borrowed system until the window closes.
     * @param system System to display for the duration of the call.
     * @param title Initial window title.
     * @param options Window dimensions and view settings.
     * @param update Optional callback receiving wall seconds before each unpaused frame is drawn.
     * @return Zero on normal exit, or one if window setup or the frame loop fails.
     */
    int physix_window(const System<double>& system, std::string_view title = "Physix Window",
                      WindowOptions options = {}, const std::function<void(double)>& update = {});

    /**
     * @brief Displays and advances a caller-owned system using the shared frame stepper.
     * @param system System advanced in place while the window is unpaused.
     * @param integrator Integrator used for each simulation step.
     * @param simulation Playback speed and timestep settings.
     * @param title Initial window title.
     * @param options Window dimensions and view settings.
     * @return Zero on normal exit, or one if window setup or the frame loop fails.
     */
    int physix_window(System<double>& system, const math::Integrator& integrator,
                      SimulationStepOptions simulation, std::string_view title = "Physix Window",
                      WindowOptions options = {});
}
