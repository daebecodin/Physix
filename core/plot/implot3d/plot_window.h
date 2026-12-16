#pragma once

#include <functional>

struct ImGuiContext;
struct ImPlot3DContext;
struct SDL_Renderer;
struct SDL_Window;

namespace Physix::Plot::detail::implot3d
{
    class PlotWindow
    {
    public:
        PlotWindow();
        ~PlotWindow();
        PlotWindow(const PlotWindow&) = delete;
        PlotWindow& operator=(const PlotWindow&) = delete;

        void run(const std::function<void()>& draw);

    private:
        void shutdown();

        ImGuiContext* previous_imgui_;
        ImPlot3DContext* previous_implot_;
        ImGuiContext* imgui_ {};
        ImPlot3DContext* implot_ {};
        SDL_Window* window_ {};
        SDL_Renderer* renderer_ {};
        bool platform_ready_ {};
        bool renderer_ready_ {};
    };
}
