#include "workspace.h"

#include "demo/presets/preset.h"
#include "render_app.h"
#include "demo/presets/catalog.h"
#include "demo/presets/tracer_disk/tracer_disk.h"

#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace Physix::Render
{
    namespace
    {
        /*
         * 
         */
        std::string window_title(std::string_view name)
        {
            return name.empty() ? std::string("Physix") : std::string("Physix  | ").append(name);
        }

        /*
         * 
         */
        SDL_Window* create_window(std::string_view name)
        {
            const auto title = window_title(name);
            auto* window = SDL_CreateWindow(title.c_str(), 1100, 760,
                                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
            if (!window)
            {
                throw std::runtime_error(SDL_GetError());
            }
            return window;
        }

        /*
         * 
         */
        bool slider(const char* name, double& value, double low, double high, const char* format,
                    ImGuiSliderFlags flags = 0)
        {
            return ImGui::SliderScalar(name, ImGuiDataType_Double, &value, &low, &high, format,
                                       flags | ImGuiSliderFlags_AlwaysClamp);
        }

        /*
         * 
         */
        void draw_arrow(ImDrawList& draw, ImVec2 from, ImVec2 to, ImU32 color, float thickness)
        {
            const float dx = to.x - from.x;
            const float dy = to.y - from.y;
            const float length = std::hypot(dx, dy);
            if (!(length >= 2.0f) || !std::isfinite(length))
            {
                return;
            }

            const float head = std::min(9.0f, length * 0.38f);
            const float ux = dx / length;
            const float uy = dy / length;
            const ImVec2 base {to.x - ux * head, to.y - uy * head};
            draw.AddLine(from, base, color, thickness);
            draw.AddTriangleFilled(to, {base.x - uy * head * 0.48f, base.y + ux * head * 0.48f},
                                   {base.x + uy * head * 0.48f, base.y - ux * head * 0.48f}, color);
        }
    }

    /*
     * 
     */
    Workspace::Workspace(const ScenePreset& preset)
        : Workspace(WorkspaceScene(preset), preset.name, preset.launch_speed_scale)
    {
        camera_fit_scale_ = preset.camera_fit_scale;
    }

    /*
     * 
     */
    Workspace::Workspace(System<double> system, std::string_view title)
        : Workspace(WorkspaceScene(std::move(system)), title)
    {}

    /*
     * 
     */
    Workspace::Workspace(WorkspaceScene scene, std::string_view title, double launch_speed_scale)
        : window_(create_window(title), SDL_DestroyWindow),
          renderer_(*window_, detail::default_shader_directory()), scene_(std::move(scene)),
          launch_speed_scale_(launch_speed_scale)
    {
        IMGUI_CHECKVERSION();
        context_ = ImGui::CreateContext();
        ImGui::SetCurrentContext(context_);
        try
        {
            ImGui::GetIO().IniFilename = nullptr;
            ImGui::StyleColorsDark();
            auto& style = ImGui::GetStyle();
            style.WindowRounding = 8.0f;
            style.FrameRounding = 5.0f;
            style.Colors[ImGuiCol_WindowBg] = {0.06f, 0.09f, 0.15f, 0.96f};
            style.Colors[ImGuiCol_MenuBarBg] = {0.08f, 0.13f, 0.21f, 1.0f};
            style.Colors[ImGuiCol_Header] = {0.14f, 0.32f, 0.51f, 1.0f};
            platform_ready_ = ImGui_ImplSDL3_InitForSDLGPU(window_.get());
            if (!platform_ready_)
            {
                throw std::runtime_error("Could not initialize Dear ImGui's SDL3 backend");
            }
            ImGui_ImplSDLGPU3_InitInfo info {};
            info.Device = renderer_.device();
            info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(info.Device, window_.get());
            renderer_ready_ = ImGui_ImplSDLGPU3_Init(&info);
            if (!renderer_ready_)
            {
                throw std::runtime_error("Could not initialize Dear ImGui's SDL GPU backend");
            }
        }
        catch (...)
        {
            shutdown_imgui();
            throw;
        }
    }

    Workspace::~Workspace()
    {
        shutdown_imgui();
    }

    void Workspace::shutdown_imgui()
    {
        ImGui::SetCurrentContext(context_);
        if (renderer_ready_)
        {
            SDL_WaitForGPUIdle(renderer_.device());
            ImGui_ImplSDLGPU3_Shutdown();
        }
        if (platform_ready_)
        {
            ImGui_ImplSDL3_Shutdown();
        }
        ImGui::DestroyContext(context_);
    }

    void Workspace::process_event(const SDL_Event& event)
    {
        ImGui::SetCurrentContext(context_);
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            close_requested_ = true;
        }
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        {
            pan_.reset();
            anchor_.reset();
            preview_.clear();
        }
    }

    const ScenePreset* Workspace::frame(double elapsed_wall_time)
    {
        if (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_MINIMIZED)
        {
            return nullptr;
        }
        ImGui::SetCurrentContext(context_);
        ImGui_ImplSDLGPU3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        menu();
        inspector();
        script_panel();
        const bool help_input = keymaps();
        if (fit_pending_)
        {
            fit_view();
        }
        try
        {
            if (!help_input)
            {
                canvas_input();
            }
            if (!paused_ && !anchor_ && !help_input)
            {
                selected_ = scene_.advance(std::min<double>(ImGui::GetIO().DeltaTime, 0.05), selected_);
            }
        }
        catch (const std::exception& error)
        {
            status_ = error.what();
            paused_ = true;
        }
        stats(elapsed_wall_time);
        draw_scene();

        ImGui::Render();
        ImDrawData* data = ImGui::GetDrawData();
        const FrameOverlay overlay {
            [data](SDL_GPUCommandBuffer* command) { ImGui_ImplSDLGPU3_PrepareDrawData(data, command); },
            [data](SDL_GPUCommandBuffer* command, SDL_GPURenderPass* pass) {
                ImGui_ImplSDLGPU3_RenderDrawData(data, command, pass);
            }
        };
        constexpr std::array background {0.022f, 0.035f, 0.063f, 1.0f};
        Camera2D drawable_camera = camera_;
        drawable_camera.zoom *= ImGui::GetIO().DisplayFramebufferScale.x;
        renderer_.set_grid_visible(grid_);
        renderer_.draw(discs_, drawable_camera, background, &overlay);

        return std::exchange(new_window_, nullptr);
    }

    void Workspace::load(const ScenePreset& preset)
    {
        try
        {
            if (preset.tracer_disk && tracer_count_ > std::numeric_limits<std::size_t>::max())
            {
                throw std::length_error("The requested tracer count exceeds this build's size range.");
            }
            Demo::PresetOptions options;
            if (preset.tracer_disk)
            {
                options.tracer_count = static_cast<std::size_t>(tracer_count_);
            }
            scene_.load(preset, options);
        }
        catch (const std::exception& error)
        {
            status_ = error.what();
            return;
        }
        launch_speed_scale_ = preset.launch_speed_scale;
        camera_fit_scale_ = preset.camera_fit_scale;
        SDL_SetWindowTitle(window_.get(), window_title(preset.name).c_str());
        selected_ = 0;
        placing_ = false;
        pan_.reset();
        anchor_.reset();
        preview_.clear();
        fit_pending_ = true;
        status_.clear();
    }

    void Workspace::menu()
    {
        if (!ImGui::BeginMainMenuBar())
        {
            return;
        }
        if (ImGui::BeginMenu("Presets"))
        {
            for (const auto& preset : Demo::preset_catalog())
            {
                /*
                 * ImGui accepts a c-style string
                 *
                 * the name field is string_view type
                 */
                if (ImGui::MenuItem(preset.name.data()))
                {
                    load(preset);
                }
            }
            ImGui::Separator();
            if (ImGui::BeginMenu("Open in new window"))
            {
                for (const auto& preset : Demo::preset_catalog())
                {

                /*
                 * ImGui accepts a c-style string
                 *
                 * the name field is string_view type
                 */
                    if (ImGui::MenuItem(preset.name.data()))
                    {
                        new_window_ = &preset;
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Create"))
        {
            ImGui::Checkbox("Particle body (200 particles)", &launch_particle_body_);
            ImGui::Checkbox("Use density", &use_density_);
            if (use_density_)
            {
                slider("Density", density_, 0.0, 10'000.0, "%.4g", ImGuiSliderFlags_Logarithmic);
            }
            else
            {
                slider("Mass", mass_, 0.0, 10'000.0, "%.4g", ImGuiSliderFlags_Logarithmic);
            }
            slider("Radius", radius_, 0.0, 1'000.0, "%.3g", ImGuiSliderFlags_Logarithmic);
            slider("Launch speed scale", launch_speed_scale_, 0.001, 1.0, "%.3f", ImGuiSliderFlags_Logarithmic);
            if (use_density_)
            {
                ImGui::Text("Mass %.5g", launch_mass());
            }
            ImGui::TextUnformatted("Drag back, then release along the arrow.");
            if (ImGui::Button("Arm placement (C)"))
            {
                placing_ = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Inspect"))
        {
            if (scene_.bodies().empty())
            {
                ImGui::TextDisabled("No bodies in this scene");
            }
            else
            {
                if (ImGui::MenuItem("None", nullptr, selected_ == 0))
                {
                    selected_ = 0;
                }
                std::vector<const Body*> solids;
                for (const auto& body : scene_.bodies())
                {
                    if (!body.particle)
                    {
                        solids.push_back(&body);
                    }
                }
                ImGuiListClipper solid_list;
                solid_list.Begin(static_cast<int>(solids.size()));
                while (solid_list.Step())
                {
                    for (int i = solid_list.DisplayStart; i < solid_list.DisplayEnd; ++i)
                    {
                        const Body& body = *solids[i];
                        char label[48];
                        std::snprintf(label, sizeof(label), "Body %llu", static_cast<unsigned long long>(body.id));
                        if (ImGui::MenuItem(label, nullptr, selected_ == body.id))
                        {
                            selected_ = body.id;
                        }
                    }
                }
                const auto clumps = scene_.clumps();
                ImGuiListClipper clump_list;
                clump_list.Begin(static_cast<int>(clumps.size()));
                while (clump_list.Step())
                {
                    for (int i = clump_list.DisplayStart; i < clump_list.DisplayEnd; ++i)
                    {
                        const auto& clump = clumps[i];
                        char label[64];
                        std::snprintf(label, sizeof(label), "Clump %llu (%zu)", static_cast<unsigned long long>(clump.id),
                                      clump.members.size());
                        if (ImGui::MenuItem(label, nullptr, selected_ == clump.id))
                        {
                            selected_ = clump.id;
                        }
                    }
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Barnes-Hut"))
        {
            const auto solver = scene_.gravity_solver();
            if (ImGui::MenuItem("Direct", nullptr, solver == GravitySolver::Direct))
            {
                scene_.set_gravity_solver(GravitySolver::Direct, scene_.opening_angle());
            }
            if (ImGui::MenuItem("Barnes-Hut", nullptr, solver == GravitySolver::BarnesHut))
            {
                scene_.set_gravity_solver(GravitySolver::BarnesHut, scene_.opening_angle());
            }

            ImGui::BeginDisabled(scene_.gravity_solver() != GravitySolver::BarnesHut);
            double angle = scene_.opening_angle();
            if (slider("Opening angle", angle, 0.0, 1.0, "%.2f"))
            {
                scene_.set_gravity_solver(GravitySolver::BarnesHut, angle);
            }
            ImGui::EndDisabled();

            ImGui::Separator();
            ImGui::InputScalar("Tracer count", ImGuiDataType_U64, &tracer_count_);
            if (ImGui::Button("Load tracer disk"))
            {
                load(Presets::TracerDisk);
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Options"))
        {
            ImGui::Checkbox("Show grid", &grid_);
            ImGui::Checkbox("Draw force lines", &force_lines_);
            ImGui::Checkbox("Draw trails", &trails_);
            ImGui::Checkbox("Merge solid bodies", &scene_.merge_solids);
            slider(methods()[scene_.method()].adaptive ? "Initial timestep" : "Timestep",
                   scene_.dt, 0.0, 10.0, "%.4f");
            double gravity = scene_.gravity();
            if (slider("Gravity G", gravity, 0.0, 1'000.0, "%.4g", ImGuiSliderFlags_Logarithmic))
            {
                scene_.set_gravity(gravity);
            }
            slider("Simulation speed", scene_.speed, 0.0, 240.0, "%.1f sim/s");
            ImGui::SliderInt("Prediction steps / frame", &prediction_steps_, 1, 20'000);
            ImGui::SliderInt("Max steps per preview segment", &prediction_sample_interval_, 1, 100);
            slider("Prediction line scale", prediction_line_scale_, 0.02, 1.0, "%.2f×");
            if (ImGui::MenuItem("Stop relative trails", nullptr, false, scene_.relative_to() != 0))
            {
                scene_.set_relative_to(0);
            }
            ImGui::EndMenu();
        }
        const auto choices = methods();
        ImGui::SetNextItemWidth(170.0f);
        if (ImGui::BeginCombo("##Integrator", choices[scene_.method()].solver.name().data()))
        {
            ImGui::SeparatorText("Fixed step");
            bool adaptive = false;
            for (std::size_t i = 0; i < choices.size(); ++i)
            {
                if (!adaptive && choices[i].adaptive)
                {
                    ImGui::SeparatorText("Adaptive");
                    adaptive = true;
                }
                if (ImGui::Selectable(choices[i].solver.name().data(), i == scene_.method()))
                {
                    scene_.set_method(i);
                    preview_.clear();
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::MenuItem(paused_ ? "Resume" : "Pause", "Space"))
        {
            paused_ = !paused_;
        }
        if (ImGui::MenuItem("Reset Camera", "F"))
        {
            fit_pending_ = true;
        }
        if (ImGui::MenuItem("Clear Scene"))
        {
            scene_.clear();
            selected_ = 0;
            anchor_.reset();
            preview_.clear();
            status_.clear();
        }
        ImGui::MenuItem("Scripting", nullptr, &scripts_);
        ImGui::EndMainMenuBar();
    }

    void Workspace::inspector()
    {
        if (scene_.bodies().empty())
        {
            selected_ = 0;
            return;
        }
        const Body* body = scene_.find(selected_);
        const Clump* clump = scene_.find_clump(selected_);
        if (!body && !clump)
        {
            selected_ = 0;
        }
        const auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos({viewport->WorkPos.x + 14, viewport->WorkPos.y + 14}, ImGuiCond_Once);
        ImGui::SetNextWindowSize({225, 0}, ImGuiCond_Always);
        bool remove = false;
        if (ImGui::Begin("Inspect", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize))
        {
            if (body || clump)
            {
                ImGui::Text("%s %llu", clump ? "Clump" : "Body", static_cast<unsigned long long>(selected_));
                ImGui::Separator();
                ImGui::Text("Mass     %.6g", clump ? clump->mass : body->mass);
                ImGui::Text("Radius   %.6g", clump ? clump->radius : body->radius);
                if (clump)
                {
                    ImGui::Text("Particles %zu", clump->members.size());
                }
                else
                {
                    ImGui::Text("Density  %.6g", body->density());
                }
                const Point position = clump ? clump->position : body->position;
                const Point velocity = clump ? clump->velocity : body->velocity;
                ImGui::Text("Position %.3g, %.3g, %.3g", position.x, position.y, position.z);
                ImGui::Text("Velocity %.3g, %.3g, %.3g", velocity.x, velocity.y, velocity.z);
                if (ImGui::Button("Relative trails"))
                {
                    scene_.set_relative_to(selected_);
                }
                ImGui::SameLine();
                remove = ImGui::Button("Delete");
            }
            else
            {
                ImGui::TextDisabled("Select a body to inspect");
            }
        }
        ImGui::End();
        if (remove)
        {
            scene_.erase(selected_);
            selected_ = 0;
        }
    }

    void Workspace::stats(double wall_seconds)
    {
        if (wall_seconds >= next_energy_sample_)
        {
            last_energy_ = scene_.energy();
            next_energy_sample_ = wall_seconds + 0.2;
        }
        const auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos({viewport->WorkPos.x + viewport->WorkSize.x - 14, viewport->WorkPos.y + 14},
                                ImGuiCond_Once, {1, 0});
        constexpr auto flags = ImGuiWindowFlags_NoResize |
                               ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;
        if (ImGui::Begin("Simulation stats", nullptr, flags))
        {
            ImGui::Text("dt             %.5g / %.5g", scene_.accepted_dt(), scene_.dt);
            ImGui::Text("Speed          %.1f sim/s", paused_ || anchor_ || help_open_ ? 0.0 : scene_.speed);
            ImGui::Text("FPS            %.1f", ImGui::GetIO().Framerate);
            ImGui::Text("Total bodies   %zu", scene_.bodies().size());
            if (!scene_.clumps().empty())
            {
                ImGui::Text("Clumps         %zu", scene_.clumps().size());
            }
            ImGui::Text("Sim time       %.2f", scene_.time());
            ImGui::Text("Run time       %.1f s", wall_seconds);
            ImGui::Text("Total energy   %.6g", last_energy_);
            if (placing_ || !status_.empty())
            {
                ImGui::Separator();
                if (placing_)
                {
                    ImGui::TextUnformatted("Placement armed (Esc cancels)");
                }
                if (!status_.empty())
                {
                    ImGui::PushTextWrapPos(245.0f);
                    ImGui::TextUnformatted(status_.c_str());
                    ImGui::PopTextWrapPos();
                }
            }
        }
        ImGui::End();
    }

    bool Workspace::keymaps()
    {
        const auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos({viewport->WorkPos.x + viewport->WorkSize.x * 0.5f,
                                viewport->WorkPos.y + viewport->WorkSize.y - 10.0f},
                               ImGuiCond_Always, {0.5f, 1.0f});
        constexpr auto hint_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;
        if (ImGui::Begin("##Keymap hint", nullptr, hint_flags))
        {
            ImGui::TextUnformatted("Press H for keymaps");
        }
        ImGui::End();

        const bool pressed = ImGui::IsKeyPressed(ImGuiKey_H, false);
        const bool opening = pressed && !help_open_ && !ImGui::GetIO().WantCaptureKeyboard;
        if (opening)
        {
            help_open_ = true;
            pan_.reset();
            anchor_.reset();
            preview_.clear();
            ImGui::OpenPopup("Keymaps");
        }
        if (!help_open_)
        {
            return false;
        }

        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
        if (ImGui::BeginPopupModal("Keymaps", &help_open_, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Simulation paused while keymaps are open.");
            ImGui::Separator();
            if (ImGui::BeginTable("Controls", 2, ImGuiTableFlags_SizingFixedFit))
            {
                constexpr const char* keys[][2] {
                    {"Left click", "Inspect a body"}, {"Left drag", "Pan the canvas"},
                    {"Right click", "Delete a body"}, {"WASD", "Pan the camera"},
                    {"Scroll", "Zoom at the pointer"}, {"F", "Fit the scene"},
                    {"C", "Toggle placement"}, {"Left drag while placing", "Pull back and release to launch"},
                    {"Space", "Pause or resume"}, {"Esc", "Cancel placement or close the workspace"},
                    {"H", "Open or close keymaps"}
                };
                for (const auto& [key, action] : keys)
                {
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(key);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(action);
                }
                ImGui::EndTable();
            }
            ImGui::Separator();
            if (ImGui::Button("Close") || (!opening && (pressed || ImGui::IsKeyPressed(ImGuiKey_Escape, false))))
            {
                help_open_ = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        return true;
    }

    void Workspace::script_panel()
    {
        if (!scripts_)
        {
            return;
        }
        ImGui::SetNextWindowSize({500, 250}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Scene script", &scripts_))
        {
            ImGui::TextUnformatted("body mass radius x y vx vy");
            ImGui::InputTextMultiline("##Script", script_, sizeof(script_), {-1, 140});
            if (ImGui::Button("Add scripted bodies"))
            {
                std::istringstream input(script_);
                std::vector<Body> additions;
                std::string text;
                int line_number = 0;
                status_.clear();
                while (std::getline(input, text))
                {
                    ++line_number;
                    std::istringstream line(text.substr(0, text.find('#')));
                    std::string command, trailing;
                    if (!(line >> command))
                    {
                        continue;
                    }
                    Body body;
                    if (command != "body" || !(line >> body.mass >> body.radius >> body.position.x >> body.position.y
                                                 >> body.velocity.x >> body.velocity.y) || line >> trailing ||
                        !std::isfinite(body.mass) || !std::isfinite(body.radius) ||
                        !std::isfinite(body.position.x) || !std::isfinite(body.position.y) ||
                        !std::isfinite(body.velocity.x) || !std::isfinite(body.velocity.y) ||
                        body.mass < 0 || body.radius < 0)
                    {
                        status_ = "Invalid body on script line " + std::to_string(line_number);
                        break;
                    }
                    additions.push_back(std::move(body));
                }
                if (status_.empty())
                {
                    for (const auto& body : additions)
                    {
                        scene_.add(body.position, body.velocity, body.mass, body.radius);
                    }
                    fit_pending_ = true;
                }
            }
        }
        ImGui::End();
    }

    ImVec2 Workspace::screen(Point point) const
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        return {static_cast<float>(size.x * 0.5 + (point.x - camera_.x) * camera_.zoom),
                static_cast<float>(size.y * 0.5 - (point.y - camera_.y) * camera_.zoom)};
    }

    Point Workspace::world(ImVec2 point) const
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        return {camera_.x + (point.x - size.x * 0.5) / camera_.zoom,
                camera_.y - (point.y - size.y * 0.5) / camera_.zoom};
    }

    BodyId Workspace::pick(ImVec2 mouse) const
    {
        for (auto it = scene_.bodies().rbegin(); it != scene_.bodies().rend(); ++it)
        {
            const ImVec2 position = screen(it->position);
            const double radius = std::max(it->radius * camera_.zoom, 6.0);
            if (Point {mouse.x - position.x, mouse.y - position.y}.squared_length() <= radius * radius)
            {
                return it->particle ? it->clump : it->id;
            }
        }
        return 0;
    }

    double Workspace::launch_mass() const
    {
        return use_density_ ? density_ * (4.0 / 3.0) * std::numbers::pi * radius_ * radius_ * radius_ : mass_;
    }

    Point Workspace::launch_velocity(Point anchor, Point pointer) const
    {
        return (anchor - pointer) * launch_speed_scale_;
    }

    void Workspace::fit_view()
    {
        std::vector<Disc> bounds;
        for (const Body& body : scene_.bodies())
        {
            bounds.push_back({.x = body.position.x, .y = body.position.y, .radius = body.radius});
        }
        const auto size = ImGui::GetIO().DisplaySize;
        if (const auto fitted = fit_camera(bounds, static_cast<int>(size.x), static_cast<int>(size.y)))
        {
            camera_ = *fitted;
            camera_.zoom *= camera_fit_scale_;
        }
        else
        {
            camera_ = {};
        }
        camera_.zoom = std::clamp(camera_.zoom, 0.001, 5000.0);
        fit_pending_ = false;
    }

    void Workspace::canvas_input()
    {
        const auto& io = ImGui::GetIO();
        if (!io.WantCaptureKeyboard)
        {
            if (ImGui::IsKeyPressed(ImGuiKey_C, false))
            {
                placing_ = !placing_;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
            {
                paused_ = !paused_;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_F, false))
            {
                fit_view();
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                if (placing_)
                {
                    placing_ = false;
                }
                else
                {
                    close_requested_ = true;
                }
            }
            if (!anchor_ && !pan_)
            {
                const int x = ImGui::IsKeyDown(ImGuiKey_D) - ImGui::IsKeyDown(ImGuiKey_A);
                const int y = ImGui::IsKeyDown(ImGuiKey_W) - ImGui::IsKeyDown(ImGuiKey_S);
                camera_.x += x * 320.0 * io.DeltaTime / camera_.zoom;
                camera_.y += y * 320.0 * io.DeltaTime / camera_.zoom;
            }
        }
        if (!placing_)
        {
            anchor_.reset();
        }
        else
        {
            pan_.reset();
        }
        const bool usable_mouse = ImGui::IsMousePosValid() && !io.WantCaptureMouse &&
                                  !ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow);
        if (usable_mouse && !anchor_ && !pan_)
        {
            if (io.MouseWheel != 0.0f)
            {
                const auto before = world(io.MousePos);
                camera_.zoom = std::clamp(camera_.zoom * std::exp(0.15 * io.MouseWheel), 0.001, 5000.0);
                const auto after = world(io.MousePos);
                camera_.x += before.x - after.x;
                camera_.y += before.y - after.y;
            }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                if (placing_)
                {
                    anchor_ = world(io.MousePos);
                }
                else
                {
                    pan_ = PanGesture {world(io.MousePos)};
                }
            }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                const auto id = pick(io.MousePos);
                scene_.erase(id);
                if (id == selected_)
                {
                    selected_ = 0;
                }
            }
        }
        if (pan_)
        {
            const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
            if (drag.x != 0.0f || drag.y != 0.0f)
            {
                pan_->dragging = true;
            }
            if (pan_->dragging && ImGui::IsMousePosValid())
            {
                const auto shift = pan_->anchor - world(io.MousePos);
                camera_.x += shift.x;
                camera_.y += shift.y;
            }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                if (!pan_->dragging && usable_mouse && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
                {
                    selected_ = pick(io.MousePos);
                }
                pan_.reset();
            }
        }
        if (anchor_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        {
            const auto anchor = *anchor_;
            anchor_.reset();
            preview_.clear();
            if (ImGui::IsMousePosValid())
            {
                const auto velocity = launch_velocity(anchor, world(io.MousePos));
                selected_ = launch_particle_body_ ? scene_.add_particle_body(anchor, velocity, launch_mass(), radius_)
                                                  : scene_.add(anchor, velocity, launch_mass(), radius_);
            }
        }
        if (anchor_ && ImGui::IsMousePosValid() && trails_ && !launch_particle_body_)
        {
            const auto velocity = launch_velocity(*anchor_, world(io.MousePos));
            const double max_chord_error = 0.25 / camera_.zoom;
            preview_.update(scene_, *anchor_, velocity, launch_mass(), prediction_steps_,
                            prediction_sample_interval_, max_chord_error);
        }
        else
        {
            preview_.clear();
        }
    }

    void Workspace::draw_scene()
    {
        auto* draw = ImGui::GetBackgroundDrawList();
        discs_.clear();
        const Point offset = scene_.trail_origin();
        const auto draw_trail = [&](const std::deque<Point>& history, int opacity) {
            for (std::size_t i = 1; i < history.size(); ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(history.size());
                draw->AddLine(screen(history[i - 1] + offset), screen(history[i] + offset),
                              IM_COL32(60, 135, 255, static_cast<int>((0.2f + 0.8f * t) * opacity)),
                              0.8f + t * 1.3f);
            }
        };
        for (const Body& body : scene_.bodies())
        {
            const bool primary = !scene_.bodies().empty() && body.id == scene_.bodies().front().id;
            const bool selected = body.id == selected_;
            const bool tracer = scene_.tracer_disk() && body.mass == 0.0;
            const std::array<float, 4> color = selected || (scene_.tracer_disk() && primary && !tracer)
                ? std::array {1.0f, 0.83f, 0.42f, 1.0f}
                : std::array {0.34f, 0.65f, 0.97f, 1.0f};
            if (body.particle)
            {
                discs_.push_back({body.position.x, body.position.y, body.radius,
                                  {0.96f, 0.69f, 0.39f, 1.0f}, ImGui::GetIO().DisplayFramebufferScale.x});
                continue;
            }
            discs_.push_back({body.position.x, body.position.y, body.radius, color,
                              (tracer ? 1.2 : 3.0) * ImGui::GetIO().DisplayFramebufferScale.x});

            if (selected)
            {
                draw->AddCircle(screen(body.position), static_cast<float>(std::max(5.0, body.radius * camera_.zoom + 4.0)),
                                IM_COL32(255, 214, 118, 220), 0, 1.5f);
            }
            if (trails_)
            {
                draw_trail(body.history, 190);
            }
            if (force_lines_ && body.mass > 0)
            {
                const auto force = acceleration(body.position, scene_.bodies(), scene_.gravity(), scene_.softening(), body.id)
                    * body.mass;
                const double magnitude = std::sqrt(force.squared_length());
                if (magnitude > 0 && std::isfinite(magnitude))
                {
                    const double start = std::max(3.0, body.radius * camera_.zoom) + 3.0;
                    const double length = std::min(86.0, 18.0 + 9.0 * std::log1p(magnitude));
                    const Point direction = force * (1.0 / (magnitude * camera_.zoom));
                    draw_arrow(*draw, screen(body.position + direction * start),
                               screen(body.position + direction * (start + length)), IM_COL32(255, 166, 91, 240), 2.0f);
                }
            }
        }
        if (trails_)
        {
            for (const auto& history : scene_.former_trails())
            {
                draw_trail(history, 68);
            }
        }
        for (const Clump& clump : scene_.clumps())
        {
            if (trails_)
            {
                draw_trail(clump.history, 225);
            }
            if (clump.id == selected_)
            {
                draw->AddCircle(screen(clump.position), static_cast<float>(std::max(5.0, clump.radius * camera_.zoom + 4.0)),
                                IM_COL32(255, 214, 118, 220), 0, 1.5f);
            }
        }

        if (placing_ && ImGui::IsMousePosValid() && (!ImGui::GetIO().WantCaptureMouse || anchor_))
        {
            const auto mouse = ImGui::GetIO().MousePos;
            const auto position = anchor_ ? screen(*anchor_) : mouse;
            draw->AddCircleFilled(position, static_cast<float>(std::max(3.0, radius_ * camera_.zoom)),
                                  IM_COL32(150, 200, 255, 115));
            if (anchor_)
            {
                draw->AddLine(position, mouse, IM_COL32(169, 190, 215, 135), 1.0f);
                const auto tip = screen(*anchor_ + (*anchor_ - world(mouse)));
                draw_arrow(*draw, position, tip, IM_COL32(245, 245, 255, 245), 2.0f);
            }
        }
        draw_preview(*draw, offset);
    }

    void Workspace::draw_preview(ImDrawList& draw, Point offset) const
    {
        const auto samples = preview_.samples();
        const double scaled_radius = radius_ * camera_.zoom * prediction_line_scale_;
        if (samples.size() < 2 || scaled_radius <= 0.0)
        {
            return;
        }

        const auto flags = draw.Flags;
        for (std::size_t i = 0; i + 1 < samples.size(); ++i)
        {
            const double taper = 0.5 + static_cast<double>(i) / static_cast<double>(samples.size());
            const float width = static_cast<float>(taper * scaled_radius);
            const float opacity = static_cast<float>(std::clamp(taper, 0.0, 1.0));
            const auto start = screen(samples[i].position + offset);
            const auto end = screen(samples[i + 1].position + offset);
            if (!std::isfinite(start.x) || !std::isfinite(start.y) ||
                !std::isfinite(end.x) || !std::isfinite(end.y))
            {
                continue;
            }

            // ImGui clamps antialiased lines to at least one pixel. Preserve narrower world-space widths.
            draw.Flags = width < 1.0f ? flags & ~ImDrawListFlags_AntiAliasedLines : flags;
            draw.AddLine(start, end, ImGui::ColorConvertFloat4ToU32({1.0f, 1.0f, 1.0f, opacity}), width);
        }
        draw.Flags = flags;
    }
}
