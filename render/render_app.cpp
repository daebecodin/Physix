#include "render_app.h"
#include <exception>
#include <utility>

std::filesystem::path Physix::Render::detail::default_shader_directory()
{
    return PHYSIX_RENDERER_SHADER_DIR;
}

namespace Physix::Render
{
    int physix_window(const System<double>& system, std::string_view title, WindowOptions options,
                      const std::function<void(double)>& update)
    {
        try
        {
            RenderApp<double> app;

            /*
             * A title view can refer to a substring. Copy it into a string
             * so open_window() can pass a null-terminated title to SDL.
             */
            const std::string sdl_title(title);
            app.open_window(sdl_title, system, std::move(options));
            app.run(update);
            return 0;
        }
        catch (const std::exception& e)
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", e.what());
            return 1;
        }
    }

    int physix_window(System<double>& system, const math::Integrator& integrator,
                      SimulationStepOptions simulation, std::string_view title, WindowOptions options)
    {
        SimulationStepper stepper;
        return physix_window(system, title, std::move(options), [&](double wall_seconds)
        {
            stepper.advance(wall_seconds, simulation, [&](double proposal)
            {
                return system.step(proposal, integrator);
            });
        });
    }
}
