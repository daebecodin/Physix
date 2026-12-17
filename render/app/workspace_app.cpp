#include "workspace_app.h"
#include "demo/presets/catalog.h"
#include "system.h"

#include <algorithm>
#include <exception>
#include <string_view>
#include <utility>
#include <vector>

namespace Physix::Render
{
    int run_workspace_app(const std::function<std::unique_ptr<Workspace>()>& open_workspace)
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
            return 1;
        }

        int result = 0;
        try
        {
            std::vector<std::unique_ptr<Workspace>> windows;
            windows.push_back(open_workspace());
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
                        {
                            (*view)->process_event(event);
                        }
                    }
                }
                if (quit)
                {
                    break;
                }

                std::erase_if(windows, [](const auto& view) { return view->closing(); });
                const double elapsed = static_cast<double>(SDL_GetTicksNS() - started) / SDL_NS_PER_SECOND;
                std::vector<const ScenePreset*> pending;
                for (const auto& view : windows)
                {
                    if (auto next = view->frame(elapsed))
                    {
                        pending.push_back(next);
                    }
                }
                for (const auto* preset : pending)
                {
                    windows.push_back(std::make_unique<Workspace>(*preset));
                }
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

    /*
     * construct a system the app from a system
     * transferring system ownership to the sdl app
     */
    int run_physix_app(System<double> system, std::string_view title) 
    {
        return run_workspace_app([&system, title] 
            {
                return std::make_unique<Workspace>(std::move(system), title);
            });
    }

    /*
     * constructing a window from a preset
     */
    using preset_info = Physix::Demo::PresetInfo;
    int run_physix_app(const preset_info& preset)
    {
        return run_workspace_app([&preset]
        {
            return std::make_unique<Workspace>(preset);
        });
    }
}


