#include "disc_renderer.h"
#include "math/numerical.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace Physix::Render
{
    namespace
    {
        struct GpuDisc
        {
            std::array<float, 4> center_and_radius;
            std::array<float, 4> color;
        };

        static_assert(sizeof(GpuDisc) == 32 && offsetof(GpuDisc, color) == 16);

        [[nodiscard]] std::runtime_error sdl_error(const std::string& operation)
        {
            return std::runtime_error(operation + ": " + SDL_GetError());
        }

        [[nodiscard]] SDL_GPUShader* load_shader(SDL_GPUDevice* device,
                                                 const std::filesystem::path& directory,
                                                 const char* name, SDL_GPUShaderStage stage,
                                                 Uint32 uniforms = 0, Uint32 buffers = 0, Uint32 samplers = 0)
        {
            const auto formats = SDL_GetGPUShaderFormats(device);
            SDL_GPUShaderCreateInfo info {};
            const char* extension;
            info.entrypoint = "main";
            if (formats & SDL_GPU_SHADERFORMAT_MSL)
            {
                info.format = SDL_GPU_SHADERFORMAT_MSL;
                info.entrypoint = "main0";
                extension = ".msl";
            }
            else if (formats & SDL_GPU_SHADERFORMAT_SPIRV)
            {
                info.format = SDL_GPU_SHADERFORMAT_SPIRV;
                extension = ".spv";
            }
            else if (formats & SDL_GPU_SHADERFORMAT_DXIL)
            {
                info.format = SDL_GPU_SHADERFORMAT_DXIL;
                extension = ".dxil";
            }
            else
            {
                throw std::runtime_error("The GPU device has no supported shader format");
            }

            const auto path = (directory / (std::string(name) + extension)).string();
            std::unique_ptr<void, decltype(&SDL_free)> code(SDL_LoadFile(path.c_str(), &info.code_size), SDL_free);
            if (!code)
            {
                throw sdl_error("Load " + path);
            }

            info.code = static_cast<const Uint8*>(code.get());
            info.stage = stage;
            info.num_uniform_buffers = uniforms;
            info.num_storage_buffers = buffers;
            info.num_samplers = samplers;
            SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
            if (!shader)
            {
                throw sdl_error("Create shader " + path);
            }
            return shader;
        }

        constexpr auto field_format = SDL_GPU_TEXTUREFORMAT_R16_FLOAT;
        constexpr auto field_usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;

        [[nodiscard]] SDL_GPUGraphicsPipeline* make_pipeline(SDL_GPUDevice* device,
                                                            const std::filesystem::path& directory,
                                                            SDL_GPUTextureFormat format, const char* vertex_name,
                                                            const char* fragment_name, bool fullscreen, bool additive,
                                                            Uint32 fragment_samplers = 0)
        {
            const auto release_shader = [device](SDL_GPUShader* shader) { SDL_ReleaseGPUShader(device, shader); };
            using Shader = std::unique_ptr<SDL_GPUShader, decltype(release_shader)>;
            Shader vertex(load_shader(device, directory, vertex_name, SDL_GPU_SHADERSTAGE_VERTEX,
                                      fullscreen ? 0 : 1, fullscreen ? 0 : 1), release_shader);
            Shader fragment(load_shader(device, directory, fragment_name, SDL_GPU_SHADERSTAGE_FRAGMENT,
                                        fullscreen ? 1 : 0, 0, fragment_samplers), release_shader);

            SDL_GPUColorTargetDescription target {};
            target.format = format;
            auto& blend = target.blend_state;
            blend.enable_blend = true;
            blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
            blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
            blend.src_color_blendfactor = additive ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            blend.dst_color_blendfactor = additive ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend.dst_alpha_blendfactor = blend.dst_color_blendfactor;

            SDL_GPUGraphicsPipelineCreateInfo info {};
            info.vertex_shader = vertex.get();
            info.fragment_shader = fragment.get();
            info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            info.target_info.color_target_descriptions = &target;
            info.target_info.num_color_targets = 1;
            SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
            if (!pipeline)
            {
                throw sdl_error(std::string("Create pipeline for ") + fragment_name);
            }
            return pipeline;
        }
    }

    std::optional<Camera2D> fit_camera(std::span<const Disc> discs, int width, int height)
    {
        if (discs.empty() || width <= 0 || height <= 0)
        {
            return std::nullopt;
        }

        double left = discs.front().x;
        double right = left;
        double bottom = discs.front().y;
        double top = bottom;
        for (const Disc& disc : discs)
        {
            left = std::min(left, disc.x - disc.radius);
            right = std::max(right, disc.x + disc.radius);
            bottom = std::min(bottom, disc.y - disc.radius);
            top = std::max(top, disc.y + disc.radius);
        }
        const double span_x = right - left;
        const double span_y = top - bottom;
        if (!std::isfinite(span_x) || !std::isfinite(span_y))
        {
            return std::nullopt;
        }
        const double normalized_span = std::max(span_x / width, span_y / height);
        const double zoom = normalized_span > 0.0 ? 0.8 / normalized_span : 1.0;
        return Camera2D {left + span_x / 2.0, bottom + span_y / 2.0, zoom};
    }

    DiscRenderer::DiscRenderer(SDL_Window& window, const std::filesystem::path& shader_directory)
        : window_(window), shader_directory_(shader_directory)
    {
        device_ = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_SPIRV |
                                      SDL_GPU_SHADERFORMAT_DXIL, false, nullptr);
        if (!device_)
        {
            throw sdl_error("Create GPU device");
        }

        try
        {
            claimed_ = SDL_ClaimWindowForGPUDevice(device_, &window_);
            if (!claimed_)
            {
                throw sdl_error("Claim GPU window");
            }

            pipeline_ = make_pipeline(device_, shader_directory_, SDL_GetGPUSwapchainTextureFormat(device_, &window_),
                                      "disc.vert", "disc.frag", false, false);
        }
        catch (...)
        {
            release();
            throw;
        }
    }

    DiscRenderer::~DiscRenderer()
    {
        release();
    }

    void DiscRenderer::release() noexcept
    {
        SDL_ReleaseGPUBuffer(device_, discs_);
        SDL_ReleaseGPUTransferBuffer(device_, transfer_);
        SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
        SDL_ReleaseGPUGraphicsPipeline(device_, grid_pipeline_);
        SDL_ReleaseGPUGraphicsPipeline(device_, field_pipeline_);
        SDL_ReleaseGPUGraphicsPipeline(device_, surface_pipeline_);
        SDL_ReleaseGPUSampler(device_, surface_sampler_);
        SDL_ReleaseGPUTexture(device_, field_);
        if (claimed_)
        {
            SDL_ReleaseWindowFromGPUDevice(device_, &window_);
        }
        SDL_DestroyGPUDevice(device_);
    }

    void DiscRenderer::reserve(std::size_t count)
    {
        if (count <= capacity_)
        {
            return;
        }

        constexpr std::size_t limit = std::numeric_limits<Uint32>::max() / sizeof(GpuDisc);
        if (count > limit)
        {
            throw std::length_error("Too many discs for a single GPU buffer");
        }

        const std::size_t capacity = std::min(std::bit_ceil(count), limit);
        const auto bytes = static_cast<Uint32>(capacity * sizeof(GpuDisc));
        SDL_GPUBufferCreateInfo buffer_info {};
        buffer_info.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
        buffer_info.size = bytes;
        SDL_GPUBuffer* buffer = SDL_CreateGPUBuffer(device_, &buffer_info);
        if (!buffer)
        {
            throw sdl_error("Allocate disc buffer");
        }

        SDL_GPUTransferBufferCreateInfo transfer_info {};
        transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transfer_info.size = bytes;
        SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transfer_info);
        if (!transfer)
        {
            const auto error = sdl_error("Allocate disc transfer buffer");
            SDL_ReleaseGPUBuffer(device_, buffer);
            throw error;
        }

        SDL_ReleaseGPUBuffer(device_, discs_);
        SDL_ReleaseGPUTransferBuffer(device_, transfer_);
        discs_ = buffer;
        transfer_ = transfer;
        capacity_ = capacity;
    }

    void DiscRenderer::initialize_surface()
    {
        if (surface_sampler_)
        {
            return;
        }
        if (!SDL_GPUTextureSupportsFormat(device_, field_format, SDL_GPU_TEXTURETYPE_2D, field_usage))
        {
            throw std::runtime_error("Smooth surfaces require an R16_FLOAT texture render target");
        }

        // Keep each successful allocation reusable if a later allocation fails.
        if (!field_pipeline_)
        {
            field_pipeline_ = make_pipeline(device_, shader_directory_, field_format,
                                            "disc.vert", "field.frag", false, true);
        }
        if (!surface_pipeline_)
        {
            surface_pipeline_ = make_pipeline(device_, shader_directory_,
                                              SDL_GetGPUSwapchainTextureFormat(device_, &window_),
                                              "surface.vert", "surface.frag", true, false, 1);
        }

        SDL_GPUSamplerCreateInfo info {};
        info.min_filter = SDL_GPU_FILTER_LINEAR;
        info.mag_filter = SDL_GPU_FILTER_LINEAR;
        info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        surface_sampler_ = SDL_CreateGPUSampler(device_, &info);
        if (!surface_sampler_)
        {
            throw sdl_error("Create surface sampler");
        }
    }

    void DiscRenderer::resize_surface(std::uint32_t width, std::uint32_t height)
    {
        // Half-resolution accumulation reduces overdraw while linear sampling smooths the contour.
        width = width / 2 + width % 2;
        height = height / 2 + height % 2;
        if (field_ && width == field_width_ && height == field_height_)
        {
            return;
        }

        SDL_GPUTextureCreateInfo info {};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = field_format;
        info.usage = field_usage;
        info.width = width;
        info.height = height;
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        SDL_GPUTexture* field = SDL_CreateGPUTexture(device_, &info);
        if (!field)
        {
            throw sdl_error("Allocate particle field");
        }
        SDL_ReleaseGPUTexture(device_, field_);
        field_ = field;
        field_width_ = width;
        field_height_ = height;
    }

    void DiscRenderer::draw(std::span<const Disc> discs, const Camera2D& camera,
                            std::array<float, 4> background, const FrameOverlay* overlay)
    {
        draw_frame({}, discs, camera, nullptr, background, overlay);
    }

    void DiscRenderer::draw_surface(std::span<const Disc> particles, const Camera2D& camera,
                                    const SurfaceStyle& surface, std::array<float, 4> background,
                                    std::span<const Disc> markers, const FrameOverlay* overlay)
    {
        if (!math::positive_finite(surface.threshold))
        {
            throw std::invalid_argument("Particle surface requires a positive finite threshold");
        }
        if (!particles.empty())
        {
            initialize_surface();
        }
        draw_frame(particles, markers, camera, &surface, background, overlay);
    }

    void DiscRenderer::draw_frame(std::span<const Disc> particles, std::span<const Disc> markers,
                                  const Camera2D& camera, const SurfaceStyle* surface,
                                  std::array<float, 4> background, const FrameOverlay* overlay)
    {
        if (!(camera.zoom > 0.0) || !std::isfinite(camera.zoom) ||
            !std::isfinite(camera.x) || !std::isfinite(camera.y))
        {
            throw std::invalid_argument("Camera requires a finite center and positive finite zoom");
        }

        if (grid_visible_ && !grid_pipeline_)
        {
            grid_pipeline_ = make_pipeline(device_, shader_directory_, SDL_GetGPUSwapchainTextureFormat(device_, &window_),
                                           "surface.vert", "grid.frag", true, false);
        }

        const std::size_t count = particles.size() + markers.size();
        reserve(count);
        if (count > 0)
        {
            auto* destination = static_cast<std::byte*>(SDL_MapGPUTransferBuffer(device_, transfer_, true));
            if (!destination)
            {
                throw sdl_error("Map disc transfer buffer");
            }

            const auto write = [&](std::span<const Disc> discs) {
                for (const Disc& disc : discs)
                {
                    const double radius = std::max(disc.radius, disc.minimum_pixel_radius / camera.zoom);
                    const GpuDisc record {
                        {static_cast<float>(disc.x - camera.x), static_cast<float>(disc.y - camera.y),
                         static_cast<float>(radius), 0.0f},
                        disc.color
                    };
                    std::memcpy(destination, &record, sizeof(record));
                    destination += sizeof(record);
                }
            };
            write(particles);
            write(markers);
            SDL_UnmapGPUTransferBuffer(device_, transfer_);
        }

        SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
        if (!command)
        {
            throw sdl_error("Acquire GPU command buffer");
        }

        try
        {
            if (overlay && overlay->prepare)
            {
                overlay->prepare(command);
            }
        }
        catch (...)
        {
            SDL_CancelGPUCommandBuffer(command);
            throw;
        }

        SDL_GPUTexture* texture {};
        Uint32 width {}, height {};
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(command, &window_, &texture, &width, &height))
        {
            const auto error = sdl_error("Acquire swapchain texture");
            SDL_CancelGPUCommandBuffer(command);
            throw error;
        }

        if (texture)
        {
            const bool draw_field = surface && !particles.empty();
            if (draw_field)
            {
                try
                {
                    resize_surface(width, height);
                }
                catch (...)
                {
                    SDL_SubmitGPUCommandBuffer(command);
                    throw;
                }
            }

            if (count > 0)
            {
                SDL_GPUTransferBufferLocation source {};
                source.transfer_buffer = transfer_;
                SDL_GPUBufferRegion target {};
                target.buffer = discs_;
                target.size = static_cast<Uint32>(count * sizeof(GpuDisc));
                SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
                SDL_UploadToGPUBuffer(copy, &source, &target, true);
                SDL_EndGPUCopyPass(copy);
            }

            const std::array<float, 4> projection {
                static_cast<float>(2.0 * camera.zoom / width),
                static_cast<float>(2.0 * camera.zoom / height), 0.0f, 0.0f
            };
            const auto draw_discs = [&](SDL_GPURenderPass* pass, SDL_GPUGraphicsPipeline* pipeline,
                                        std::size_t disc_count, std::size_t first_disc) {
                SDL_BindGPUGraphicsPipeline(pass, pipeline);
                SDL_BindGPUVertexStorageBuffers(pass, 0, &discs_, 1);
                SDL_PushGPUVertexUniformData(command, 0, projection.data(), sizeof(projection));
                SDL_DrawGPUPrimitives(pass, static_cast<Uint32>(disc_count * 6), 1,
                                      static_cast<Uint32>(first_disc * 6), 0);
            };

            if (draw_field)
            {
                SDL_GPUColorTargetInfo field_target {};
                field_target.texture = field_;
                field_target.load_op = SDL_GPU_LOADOP_CLEAR;
                field_target.store_op = SDL_GPU_STOREOP_STORE;
                field_target.cycle = true;
                SDL_GPURenderPass* field_pass = SDL_BeginGPURenderPass(command, &field_target, 1, nullptr);
                draw_discs(field_pass, field_pipeline_, particles.size(), 0);
                SDL_EndGPURenderPass(field_pass);
            }

            SDL_GPUColorTargetInfo color_target {};
            color_target.texture = texture;
            color_target.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target.store_op = SDL_GPU_STOREOP_STORE;
            color_target.clear_color = {background[0], background[1], background[2], background[3]};
            SDL_GPURenderPass* render = SDL_BeginGPURenderPass(command, &color_target, 1, nullptr);
            if (grid_visible_)
            {
                // Power-of-two spacing keeps the grid readable through large zoom changes.
                const double step = std::exp2(std::ceil(6.0 - std::log2(camera.zoom)));
                const double major_step = step * 4.0;
                if (step > 0.0 && std::isfinite(major_step))
                {
                    const auto phase_x = [&](double interval) {
                        return static_cast<float>(0.5 * width - std::fmod(camera.x, interval) * camera.zoom);
                    };
                    const auto phase_y = [&](double interval) {
                        return static_cast<float>(0.5 * height + std::fmod(camera.y, interval) * camera.zoom);
                    };
                    const std::array<float, 8> settings {
                        phase_x(step), phase_y(step), static_cast<float>(step * camera.zoom), 0.0f,
                        phase_x(major_step), phase_y(major_step), static_cast<float>(major_step * camera.zoom), 0.0f
                    };
                    SDL_BindGPUGraphicsPipeline(render, grid_pipeline_);
                    SDL_PushGPUFragmentUniformData(command, 0, settings.data(), sizeof(settings));
                    SDL_DrawGPUPrimitives(render, 3, 1, 0, 0);
                }
            }
            if (draw_field)
            {
                const std::array<float, 8> settings {
                    surface->color[0], surface->color[1], surface->color[2], surface->color[3],
                    surface->threshold, 1.0f / field_width_, 1.0f / field_height_, 0.0f
                };
                const SDL_GPUTextureSamplerBinding binding {field_, surface_sampler_};
                SDL_BindGPUGraphicsPipeline(render, surface_pipeline_);
                SDL_BindGPUFragmentSamplers(render, 0, &binding, 1);
                SDL_PushGPUFragmentUniformData(command, 0, settings.data(), sizeof(settings));
                SDL_DrawGPUPrimitives(render, 3, 1, 0, 0);
            }
            if (!markers.empty())
            {
                draw_discs(render, pipeline_, markers.size(), particles.size());
            }
            if (overlay && overlay->draw)
            {
                try
                {
                    overlay->draw(command, render);
                }
                catch (...)
                {
                    SDL_EndGPURenderPass(render);
                    SDL_SubmitGPUCommandBuffer(command);
                    throw;
                }
            }
            SDL_EndGPURenderPass(render);
        }

        if (!SDL_SubmitGPUCommandBuffer(command))
        {
            throw sdl_error("Submit GPU frame");
        }
    }
}
