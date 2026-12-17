#include "workspace_app.h"
#include "demo/presets/binary/binary_preset.h"

#include <SDL3/SDL_main.h>

int main(int, char**)
{
    namespace render = Physix::Render;
    namespace presets = Physix::Presets;

    return render::run_physix_app(presets::Binary);
}
