#pragma once

#include "disc_renderer.h"
#include "workspace_scene.h"
#include "core/system/system.h"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <memory>

namespace Physix::Render
{
    /** @brief A Physix window equipped with the common scene editor and simulation controls. */
    class Workspace
    {
        public:
            explicit Workspace(const ScenePreset& preset);
            Workspace(System<double> system, std::string_view title);
            Workspace(WorkspaceScene scene, std::string_view title, double launch_speed_scale = 0.01);
            ~Workspace();
            Workspace(const Workspace&) = delete;
            Workspace& operator=(const Workspace&) = delete;

            SDL_Window* window() const { return window_.get(); }
            const System<double>& system() const { return scene_.system(); }
            bool closing() const { return close_requested_; }
            void process_event(const SDL_Event& event);
            const ScenePreset* frame(double elapsed_wall_time);

        private:
            struct PanGesture
            {
                Point anchor;
                bool dragging {};
            };

            void menu();
            void inspector();
            void stats(double wall_seconds);
            bool keymaps();
            void script_panel();
            void canvas_input();
            void fit_view();
            void load(const ScenePreset& preset);
            void draw_scene();
            void draw_preview(ImDrawList& draw, Point offset) const;
            void shutdown_imgui();
            ImVec2 screen(Point world) const;
            Point world(ImVec2 screen) const;
            BodyId pick(ImVec2 mouse) const;
            double launch_mass() const;
            Point launch_velocity(Point anchor, Point pointer) const;

            std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window_;
            DiscRenderer renderer_;
            WorkspaceScene scene_;
            ImGuiContext* context_ {};
            bool platform_ready_ {}, renderer_ready_ {}, close_requested_ {};
            bool paused_ {}, placing_ {}, use_density_ {}, force_lines_ {}, trails_ = true, scripts_ {};
            bool fit_pending_ = true;
            bool grid_ = true, help_open_ {};
            bool launch_particle_body_ {};
            double mass_ = 12.0, radius_ = 5.0, density_ = 0.02;
            double launch_speed_scale_;
            double camera_fit_scale_ = 1.0;
            int prediction_steps_ = 1200;
            int prediction_sample_interval_ = 10;
            double prediction_line_scale_ = 0.15;
            ImU64 tracer_count_ = WorkspaceScene::default_tracers;
            BodyId selected_ {};
            Camera2D camera_;
            std::optional<PanGesture> pan_;
            std::optional<Point> anchor_;
            const ScenePreset* new_window_ {};
            OrbitPreview preview_;
            std::vector<Disc> discs_;
            std::string status_;
            char script_[4096] = "# body mass radius x y vx vy\nbody 100 8 0 0 0 0\nbody 1 3 70 0 0 1.2\n";
            double last_energy_ {}, next_energy_sample_ {};
        };
}
