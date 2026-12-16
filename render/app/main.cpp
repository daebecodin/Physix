#include "workspace.h"
#include "scene_presets.h"

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <exception>
#include <vector>

int main(int, char**)
{
    using Physix::Render::ScenePreset;
    using Physix::Render::Workspace;
    namespace presets = Physix::Render::presets;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        return 1;
    }

    int result = 0;
    try
    {
        std::vector<std::unique_ptr<Workspace>> windows;
        windows.push_back(std::make_unique<Workspace>(presets::binary));
        const Uint64 started = SDL_GetTicksNS();
        bool quit = false;
        while (!quit && !windows.empty())
        {
            SDL_Event event {};
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT)
                {
                    quit = true;
                    break;
                }
                if (auto* window = SDL_GetWindowFromEvent(&event))
                {
                    const auto view = std::ranges::find_if(windows, [window](const auto& candidate) {
                        return candidate->window() == window;
                    });
                    if (view != windows.end())
                        (*view)->process_event(event);
                }
            }
            if (quit)
                break;

            std::erase_if(windows, [](const auto& view) { return view->closing(); });
            const double elapsed = static_cast<double>(SDL_GetTicksNS() - started) / SDL_NS_PER_SECOND;
            std::vector<const ScenePreset*> pending;
            for (const auto& view : windows)
                if (auto next = view->frame(elapsed))
                    pending.push_back(next);
            for (const auto* preset : pending)
                windows.push_back(std::make_unique<Workspace>(*preset));
            SDL_Delay(1);
        }
    }
    catch (const std::exception& error)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", error.what());
        result = 1;
    }
    SDL_Quit();
    return result;
}
