#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>

struct SDL_Window;
struct SDL_GPUDevice;
struct SDL_GPUGraphicsPipeline;
struct SDL_GPUBuffer;
struct SDL_GPUTransferBuffer;
struct SDL_GPUSampler;
struct SDL_GPUTexture;
struct SDL_GPUCommandBuffer;
struct SDL_GPURenderPass;

namespace Physix::Render
{
    struct Disc
    {
        double x {};
        double y {};
        double radius {};
        std::array<float, 4> color {1.0f, 1.0f, 1.0f, 1.0f};
        double minimum_pixel_radius {};
    };

    struct Camera2D
    {
        double x {};
        double y {};
        double zoom = 1.0; ///< Drawable pixels per world unit.
    };

    /** @brief Appearance of an isocontour in the summed particle field. */
    struct SurfaceStyle
    {
        float threshold = 0.5f;
        std::array<float, 4> color {0.23f, 0.78f, 0.78f, 1.0f};
    };

    /** @brief Optional GPU overlay recorded in the same frame as the scene. */
    struct FrameOverlay
    {
        std::function<void(SDL_GPUCommandBuffer*)> prepare;
        std::function<void(SDL_GPUCommandBuffer*, SDL_GPURenderPass*)> draw;
    };

    /** @brief Frames world-space disc bounds within a drawable measured in pixels. */
    std::optional<Camera2D> fit_camera(std::span<const Disc> discs, int width, int height);

    /** @brief Draws world-space discs into a caller-owned SDL window. */
    class DiscRenderer
    {
        public:
            /** @brief Claims the window for GPU drawing. The window must outlive the renderer. */
            DiscRenderer(SDL_Window& window, const std::filesystem::path& shader_directory);
            ~DiscRenderer();

            DiscRenderer(const DiscRenderer&) = delete;
            DiscRenderer& operator=(const DiscRenderer&) = delete;

            /** @brief Clears and presents a frame, drawing discs in input order. */
            void draw(std::span<const Disc> discs, const Camera2D& camera,
                      std::array<float, 4> background, const FrameOverlay* overlay = nullptr);

            /** @brief Accumulates world-space footprints, shades their surface, then draws solid markers. */
            void draw_surface(std::span<const Disc> particles, const Camera2D& camera,
                              const SurfaceStyle& surface, std::array<float, 4> background,
                              std::span<const Disc> markers = {}, const FrameOverlay* overlay = nullptr);

            SDL_GPUDevice* device() const { return device_; }
            void set_grid_visible(bool visible) { grid_visible_ = visible; }

        private:
            void release() noexcept;
            void reserve(std::size_t count);
            void initialize_surface();
            void resize_surface(std::uint32_t width, std::uint32_t height);
            void draw_frame(std::span<const Disc> particles, std::span<const Disc> markers,
                            const Camera2D& camera, const SurfaceStyle* surface,
                            std::array<float, 4> background, const FrameOverlay* overlay);

            SDL_Window& window_;
            std::filesystem::path shader_directory_;
            SDL_GPUDevice* device_ {};
            SDL_GPUGraphicsPipeline* pipeline_ {};
            SDL_GPUGraphicsPipeline* grid_pipeline_ {};
            SDL_GPUBuffer* discs_ {};
            SDL_GPUTransferBuffer* transfer_ {};
            SDL_GPUGraphicsPipeline* field_pipeline_ {};
            SDL_GPUGraphicsPipeline* surface_pipeline_ {};
            SDL_GPUSampler* surface_sampler_ {};
            SDL_GPUTexture* field_ {};
            std::uint32_t field_width_ {}, field_height_ {};
            std::size_t capacity_ {};
            bool claimed_ {};
            bool grid_visible_ {};
    };
}
