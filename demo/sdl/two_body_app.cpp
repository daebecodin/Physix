#include "app/workspace_app.h"
#include "demo/two_body_system.h"

#include <SDL3/SDL_main.h>

int main(int, char**)
{
    namespace render = Physix::Render;
    namespace demo = Physix::Demo;

    return render::run_physix_app(demo::make_two_body_system(), "Two-body orbit");
}
