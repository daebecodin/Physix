#include "workspace_app.h"
#include "demo/presets/catalog.h"

#include <SDL3/SDL_main.h>

int main(int argc, char** argv)
{
    using Physix::Render::Workspace;
    namespace demo = Physix::Demo;
    const auto* preset = argc == 1 ? &demo::preset_info(Preset::Binary) : demo::find_preset(argv[1]);
    if (argc > 2 || !preset)
    {
        SDL_Log("Usage: physix_sdl [preset name]");
        for (const auto& entry : demo::preset_catalog())
        {
            SDL_Log("  %s", entry.name);
        }
        return 1;
    }

    return Physix::Render::run_workspace_app([preset] {
        return std::make_unique<Workspace>(*preset);
    });
}
