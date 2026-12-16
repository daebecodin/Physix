#include "plot_window.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <implot3d.h>

#include <stdexcept>

namespace Physix::Plot::detail::implot3d
{
    PlotWindow::PlotWindow()
        : previous_imgui_(ImGui::GetCurrentContext()), previous_implot_(ImPlot3D::GetCurrentContext())
    {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        {
            throw std::runtime_error(SDL_GetError());
        }

        try
        {
            if (!SDL_CreateWindowAndRenderer("Physix plots", 960, 720,
                    SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window_, &renderer_))
            {
                throw std::runtime_error(SDL_GetError());
            }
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
            {
                throw std::runtime_error("Could not initialize Dear ImGui for SDL3 plots.");
            }
        }
        catch (...)
        {
            shutdown();
            throw;
        }
    }

    PlotWindow::~PlotWindow()
    {
        shutdown();
    }

    void PlotWindow::run(const std::function<void()>& draw)
    {
        const auto window_id = SDL_GetWindowID(window_);
        for (;;)
        {
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT ||
                    (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window_id))
                {
                    return;
                }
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
            {
                draw();
            }
            ImGui::End();
            ImGui::Render();

            const auto scale = ImGui::GetIO().DisplayFramebufferScale;
            SDL_SetRenderScale(renderer_, scale.x, scale.y);
            SDL_SetRenderDrawColor(renderer_, 15, 20, 29, 255);
            SDL_RenderClear(renderer_);
            ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
            if (!SDL_RenderPresent(renderer_))
            {
                throw std::runtime_error(SDL_GetError());
            }
        }
    }

    void PlotWindow::shutdown()
    {
        if (renderer_ready_)
        {
            ImGui_ImplSDLRenderer3_Shutdown();
        }
        if (platform_ready_)
        {
            ImGui_ImplSDL3_Shutdown();
        }
        if (implot_)
        {
            ImPlot3D::DestroyContext(implot_);
        }
        if (imgui_)
        {
            ImGui::DestroyContext(imgui_);
        }
        ImPlot3D::SetCurrentContext(previous_implot_);
        ImGui::SetCurrentContext(previous_imgui_);
        if (renderer_)
        {
            SDL_DestroyRenderer(renderer_);
        }
        if (window_)
        {
            SDL_DestroyWindow(window_);
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
}
