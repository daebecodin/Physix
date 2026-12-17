#include "demo/two_body_system.h"
#include "integrators/leapfrog.h"
#include "render_app.h"

#include <SDL3/SDL_main.h>

int main(int, char**)
{
    namespace demo = Physix::Demo;
    namespace render = Physix::Render;

    auto system = demo::make_two_body_system();
    const math::LeapfrogIntegrator integrator;

    return render::physix_window(system, integrator, {.dt = demo::two_body_timestep}, "Two-body orbit");
}
