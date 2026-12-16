#include "render/app/workspace_app.h"

#include <SDL3/SDL_main.h>

#include <array>
#include <cmath>
#include <memory>
#include <utility>

namespace
{
    System<double> build_planetary_system()
    {
        constexpr double gravity = 1.0;
        constexpr double star_mass = 1'000.0;
        const double mu = gravity * star_mass;

        constexpr double inner_orbit = 40.0;
        constexpr double middle_orbit = 78.0;
        constexpr double outer_orbit = 130.0;
        constexpr double comet_periapsis = 24.0;
        constexpr double comet_apoapsis = 190.0;
        constexpr double comet_semimajor_axis = (comet_periapsis + comet_apoapsis) / 2.0;
        // Vis-viva gives the comet's tangential speed at its farthest point.
        const double comet_speed = std::sqrt(mu * (2.0 / comet_apoapsis - 1.0 / comet_semimajor_axis));

        const std::array bodies {
            ParticleInitialConditions{.name = "Star", .mass = star_mass, .radius = 8.0},
            ParticleInitialConditions{
                .name = "Inner planet", .mass = 0.8, .radius = 2.0,
                .position = {inner_orbit, 0.0, 0.0},
                .velocity = {0.0, std::sqrt(mu / inner_orbit), 0.0}
            },
            ParticleInitialConditions{
                .name = "Middle planet", .mass = 1.5, .radius = 3.0,
                .position = {0.0, middle_orbit, 0.0},
                .velocity = {-std::sqrt(mu / middle_orbit), 0.0, 0.0}
            },
            ParticleInitialConditions{
                .name = "Outer planet", .mass = 3.0, .radius = 4.0,
                .position = {-outer_orbit, 0.0, 0.0},
                .velocity = {0.0, -std::sqrt(mu / outer_orbit), 0.0}
            },
            ParticleInitialConditions{
                .name = "Comet", .mass = 0.0, .radius = 1.2,
                .position = {0.0, -comet_apoapsis, 0.0},
                .velocity = {comet_speed, 0.0, 0.0}
            }
        };
        return System<double>::build(bodies, gravity, 0.0);
    }
}

int main(int, char**)
{
    namespace render = Physix::Render;
    return render::run_workspace_app([] {
        render::WorkspaceScene scene{build_planetary_system()};
        scene.set_relative_to(scene.bodies().front().id);
        return std::make_unique<render::Workspace>(std::move(scene), "Custom planetary system", 0.06);
    });
}
