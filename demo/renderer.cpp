#include "render_app.h"
#include "barns-hut/bhtree.h"
#include "demo/presets/catalog.h"
#include "integrators/leapfrog.h"
#include "math/numerical.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <exception>
#include <span>
#include <vector>

namespace
{
    namespace render = Physix::Render;

    using Vec3 = std::array<double, 3>;
    using render::Disc;

    constexpr double timestep = 0.04;

    struct Parcel
    {
        Vec3 position;
        Vec3 velocity;
        double mass;
        double radius;
    };

    double separation_squared(const Vec3& a, const Vec3& b)
    {
        return math::squaredMagnitude(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
    }

    class AccretionDemo
    {
        public:
            explicit AccretionDemo(const System<double>& initial)
                : gravity(initial.gravity()), softening(initial.gravity_softening()),
                  opening_angle(initial.barnes_hut_opening_angle())
            {
                const auto& batch = initial.particle_batch();
                parcels_.reserve(initial.size());
                for (std::size_t i = 0; i < initial.size(); ++i)
                {
                    parcels_.push_back({{batch.x()[i], batch.y()[i], batch.z()[i]},
                                        {batch.vx()[i], batch.vy()[i], batch.vz()[i]},
                                        batch.masses()[i], batch.radii()[i]});
                }
                initial_parcel_mass = parcels_.at(1).mass;
            }

            double seed_mass() const { return initial_parcel_mass; }

            void step()
            {
                const auto stride = 3 * parcels_.size();
                state_.resize(2 * stride);
                masses_.resize(parcels_.size());
                for (std::size_t i = 0; i < parcels_.size(); ++i)
                {
                    const auto& parcel = parcels_[i];
                    std::ranges::copy(parcel.position, state_.begin() + 3 * i);
                    std::ranges::copy(parcel.velocity, state_.begin() + stride + 3 * i);
                    masses_[i] = parcel.mass;
                }

                integrator_.step(state_, [&](std::span<const double> trial, std::span<double> derivative) {
                    std::ranges::copy(trial.last(stride), derivative.begin());
                    math::computeBarnesHutAccelerations(trial.first(stride), masses_, gravity,
                                                        derivative.last(stride), opening_angle, softening);
                }, timestep);

                for (std::size_t i = 0; i < parcels_.size(); ++i)
                {
                    std::ranges::copy(std::span(state_).subspan(3 * i, 3), parcels_[i].position.begin());
                    std::ranges::copy(std::span(state_).subspan(stride + 3 * i, 3), parcels_[i].velocity.begin());
                }
                accrete_contacts();
                time_ += timestep;
            }

            std::span<const Parcel> parcels() const { return parcels_; }
            double time() const { return time_; }

            double largest_moonlet() const
            {
                double largest = 0.0;
                const Parcel& primary = parcels_.front();
                for (const auto& parcel : std::span(parcels_).subspan(1))
                {
                    const double distance_squared = separation_squared(parcel.position, primary.position);
                    const double accretion_limit = 2.9 * primary.radius;
                    if (parcel.mass <= std::max(largest, initial_parcel_mass) ||
                        distance_squared <= accretion_limit * accretion_limit)
                    {
                        continue;
                    }
                    const double escape_squared = 2.0 * gravity * (primary.mass + parcel.mass) /
                        std::sqrt(distance_squared + softening * softening);
                    if (separation_squared(parcel.velocity, primary.velocity) < escape_squared)
                    {
                        largest = parcel.mass;
                    }
                }
                return largest;
            }

        private:
            void accrete_contacts()
            {
                for (std::size_t i = 0; i < parcels_.size(); ++i)
                {
                    auto& first = parcels_[i];
                    if (first.mass == 0.0)
                    {
                        continue;
                    }
                    for (std::size_t j = i + 1; j < parcels_.size(); ++j)
                    {
                        auto& second = parcels_[j];
                        const double contact = first.radius + second.radius;
                        const double distance_squared = separation_squared(first.position, second.position);
                        if (second.mass == 0.0 || distance_squared > contact * contact)
                        {
                            continue;
                        }

                        const double mass = first.mass + second.mass;
                        if (i != 0)
                        {
                            const Parcel& primary = parcels_.front();
                            const double orbit_radius = std::sqrt(separation_squared(first.position, primary.position));
                            const double hill_radius = orbit_radius * std::cbrt(mass / (3.0 * primary.mass));
                            const double escape_squared = 2.0 * gravity * mass /
                                std::sqrt(distance_squared + softening * softening);
                            if (orbit_radius < 2.9 * primary.radius || contact > hill_radius ||
                                separation_squared(first.velocity, second.velocity) > escape_squared)
                            {
                                continue;
                            }
                        }

                        // A perfectly inelastic merge conserves mass and linear momentum.
                        const double fraction = second.mass / mass;
                        for (std::size_t axis = 0; axis < 3; ++axis)
                        {
                            first.position[axis] = std::lerp(first.position[axis], second.position[axis], fraction);
                            first.velocity[axis] = std::lerp(first.velocity[axis], second.velocity[axis], fraction);
                        }
                        first.mass = mass;
                        first.radius = (i == 0 ? 1.0 : 1.25) * std::cbrt(mass);
                        second.mass = 0.0;
                    }
                }
                std::erase_if(parcels_, [](const Parcel& parcel) { return parcel.mass == 0.0; });
            }

            double gravity, softening, opening_angle, initial_parcel_mass;
            std::vector<Parcel> parcels_;
            std::vector<double> state_;
            std::vector<double> masses_;
            math::LeapfrogIntegrator integrator_;
            double time_ {};
    };

    void update_view(const AccretionDemo& simulation, std::span<Disc> debris, Disc& primary)
    {
        const auto parcels = simulation.parcels();
        const auto& earth = parcels.front();
        primary.radius = earth.radius;
        for (std::size_t i = 0; i < debris.size(); ++i)
        {
            if (i + 1 >= parcels.size())
            {
                debris[i] = {};
                continue;
            }
            const auto& parcel = parcels[i + 1];
            debris[i] = {.x = parcel.position[0] - earth.position[0], .y = parcel.position[1] - earth.position[1],
                         .radius = parcel.radius * 3.0};
        }
    }

    void run()
    {
        AccretionDemo simulation(Physix::Demo::build_preset(Preset::MoonDisk));
        std::vector<Disc> debris(simulation.parcels().size() - 1);
        std::array<Disc, 1> primary {Disc {.color = {0.28f, 0.47f, 0.85f, 1.0f}}};
        update_view(simulation, debris, primary.front());
        render::RenderApp app;
        const auto window = app.open_surface_window("Physix | Moon formation", debris,
            {.surface = {.threshold = 0.18f, .color = {0.94f, 0.67f, 0.33f, 1.0f}}, .markers = primary});

        double pending = 0.0;
        double title_time = -1.0;
        app.run([&](double seconds) {
            // Cap catch-up work so input remains responsive during expensive early disk steps.
            pending = std::min(pending + 8.0 * seconds, 8.0 * timestep);
            while (pending >= timestep)
            {
                simulation.step();
                pending -= timestep;
            }
            update_view(simulation, debris, primary.front());
            if (simulation.time() - title_time >= 1.0)
            {
                const double largest = simulation.largest_moonlet();
                char title[160];
                std::snprintf(title, sizeof(title),
                              "Physix | Moon formation  •  time %.0f  •  debris %zu  •  largest bound clump %.0fx seed mass",
                              simulation.time(), simulation.parcels().size() - 1, largest / simulation.seed_mass());
                SDL_SetWindowTitle(SDL_GetWindowFromID(window), title);
                title_time = simulation.time();
            }
        });
    }
}

int main(int, char**)
{
    try
    {
        run();
    }
    catch (const std::exception& error)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", error.what());
        return 1;
    }
    return 0;
}
