#pragma once

#include "disc_renderer.h"
#include "system/system.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Physix::Render
{
    /** @brief View settings for a top-down System frame. */
    struct SystemRenderOptions
    {
        std::array<float, 4> background {0.025f, 0.04f, 0.075f, 1.0f};
        std::array<float, 4> body_color {1.0f, 0.69f, 0.30f, 1.0f};
        std::function<double(const sph::GasSample&)> gas_value = [](const sph::GasSample& sample) {
            return sample.density;
        };
        std::array<double, 2> gas_range {0.0, 1.0}; ///< Palette endpoints for the selected gas quantity.
        std::optional<SurfaceStyle> gas_surface; ///< Draw gas footprints as a continuous surface when set.
    };

    /** @brief Renders an accepted Physix state without advancing the simulation. */
    template <class Real>
    class SystemRenderer
    {
        public:
            /** @brief Configures a renderer that borrows the window and system. */
            class Builder
            {
                public:
                    Builder(SDL_Window& window, std::filesystem::path shaders, const System<Real>& system)
                        : window_(window), shaders_(std::move(shaders)), system_(system) {}
                    Builder(SDL_Window&, std::filesystem::path, const System<Real>&&) = delete;

                    Builder& options(SystemRenderOptions options)
                    {
                        options_ = std::move(options);
                        return *this;
                    }

                    /** @brief Builds the renderer and samples its initial frame. */
                    SystemRenderer build() const
                    {
                        return SystemRenderer(window_, shaders_, system_, options_);
                    }

                private:
                    SDL_Window& window_;
                    std::filesystem::path shaders_;
                    const System<Real>& system_;
                    SystemRenderOptions options_;
            };

            /** @brief Captures body and gas data at the same accepted system time. */
            void refresh()
            {
                const auto bodies = system_.sample_bodies();
                const auto gas = system_.sample_gas();
                const auto [low, high] = options_.gas_range;
                std::vector<Disc> frame;
                frame.reserve(bodies.size() + gas.particles.size());
                for (const auto& sample : gas.particles)
                {
                    const double value = options_.gas_surface ? low : options_.gas_value(sample);
                    const float t = !options_.gas_surface && std::isfinite(value)
                        ? static_cast<float>(std::clamp((value - low) / (high - low), 0.0, 1.0)) : 0.0f;
                    frame.push_back({
                        .x = sample.particle.position[0], .y = sample.particle.position[1],
                        .radius = (options_.gas_surface ? 2.0 : 0.25) * sample.smoothing_length,
                        .color = {std::lerp(0.20f, 0.86f, t), std::lerp(0.44f, 0.97f, t), 1.0f, 1.0f},
                        .minimum_pixel_radius = options_.gas_surface ? 0.0 : 1.0
                    });
                }
                for (const auto& body : bodies)
                {
                    frame.push_back({.x = body.position[0], .y = body.position[1],
                                     .radius = std::max(0.0, body.radius), .color = options_.body_color,
                                     .minimum_pixel_radius = 3.0});
                }
                discs_ = std::move(frame);
                gas_count_ = gas.particles.size();
            }

            /** @brief Draws the cached frame, allowing the camera to move between samples. */
            void draw(const Camera2D& camera)
            {
                if (options_.gas_surface)
                {
                    const std::span<const Disc> discs = discs_;
                    renderer_.draw_surface(discs.first(gas_count_), camera, *options_.gas_surface,
                                           options_.background, discs.subspan(gas_count_));
                }
                else
                {
                    renderer_.draw(discs_, camera, options_.background);
                }
            }

            /** @brief Returns a camera that frames the current sample, if it has drawable bounds. */
            std::optional<Camera2D> fit_camera(int width, int height) const
            {
                return Physix::Render::fit_camera(discs_, width, height);
            }

        private:
            SystemRenderer(SDL_Window& window, const std::filesystem::path& shaders,
                           const System<Real>& system, SystemRenderOptions options)
                : system_(system), options_(std::move(options)), renderer_(window, shaders)
            {
                const auto [low, high] = options_.gas_range;
                if (!options_.gas_surface &&
                    (!options_.gas_value || !std::isfinite(low) || !std::isfinite(high - low) || high <= low))
                {
                    throw std::invalid_argument("Gas coloring requires a diagnostic and an increasing finite range");
                }
                refresh();
            }

            const System<Real>& system_;
            SystemRenderOptions options_;
            DiscRenderer renderer_;
            std::vector<Disc> discs_;
            std::size_t gas_count_ {};
    };
}
