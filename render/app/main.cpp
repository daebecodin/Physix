#include "app/workspace.h"
#include "workspace_app.h"
#include "demo/presets/solitary/solitary_preset.h"

#include <SDL3/SDL_main.h>
#include <memory>
#include <type_traits>

int main(int, char**)
{
    namespace render = Physix::Render;

    return render::run_workspace_app([] {
            return std::make_unique<render::Workspace>(
                    Physix::Presets::Solitary
            );
            });
}
