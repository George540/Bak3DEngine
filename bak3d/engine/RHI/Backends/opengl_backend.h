/* ===========================================================================
The MIT License (MIT)

Copyright (c) 2022-2026 George Mavroeidis - GeoGraphics

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
=========================================================================== */

#pragma once

#include <unordered_map>
#include <vector>

#include "rhi_backend.h"


using namespace RHI;

/**
 * OpenGL RHI backend. OpenGL is much simpler and is immediate-mode.
 * OpenGL compiles shaders into a GL shader object and links shaders into a program
 * and applies state when pipeline is bound.
 */
class OpenGLBackend final : public RHIBackend
{
public:
    bool initialize(const RHISurfaceDescriptor& surface) override;
    void shutdown() override;

    RHIBackendType get_type() const override { return RHIBackendType::OpenGL; }
    const RHICapabilities& get_capabilities() const override { return m_capabilities; }
    void invalidate_state_cache() override;
    std::uint64_t create_fence() override;
    RHIFenceStatus wait_fence(std::uint64_t fence, std::uint64_t timeout_ns) override;
    void destroy_fence(std::uint64_t fence) override;
    void wait_idle() override;
    std::vector<RHIBindingRequirement> reflect_bindings(std::uint64_t pipeline) override;

    // Buffers
    std::uint64_t create_buffer(RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage, const char* debug_name) override;
    void destroy_buffer(std::uint64_t handle) override;
    void bind_buffer(std::uint64_t handle, RHIBufferTarget target) override;
    void unbind_buffer(RHIBufferTarget target) override;
    void replace_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage) override;
    void update_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t offset, std::size_t size, const void* data) override;
    void bind_buffer_at(std::uint64_t handle, RHIBufferTarget target, std::uint32_t binding) override;
    void clear_storage_buffer(std::uint64_t handle) override;
    bool write_atomic_counter(std::uint64_t handle, std::uint32_t value) override;
    bool read_atomic_counter(std::uint64_t handle, std::uint32_t& value) override;
    void insert_barrier(RHIBarrier barrier) override;
    void transition_resource(std::uint64_t handle, RHIResourceKind kind, RHIResourceState before, RHIResourceState after) override;

    // Render targets
    std::uint64_t create_render_target(const RHIRenderTargetDescriptor& render_target_descriptor) override;
    void destroy_render_target(std::uint64_t handle) override;
    void resize_render_target(std::uint64_t handle, std::uint32_t width, std::uint32_t height) override;
    std::uint64_t get_render_target_color_attachment(std::uint64_t handle, std::uint32_t index) const override;
    std::uint64_t get_render_target_depth_attachment(std::uint64_t handle) const override;
    void resolve_render_target(std::uint64_t source, std::uint64_t destination, std::uint32_t width, std::uint32_t height) override;
    void bind_render_target_layer(std::uint64_t handle, std::uint32_t layer) override;

    std::uint64_t create_swapchain(const RHISwapchainDescriptor& swapchain_descriptor) override;
    void destroy_swapchain(std::uint64_t handle) override;
    void resize_swapchain(std::uint64_t handle, std::uint32_t width, std::uint32_t height) override;
    void set_swapchain_present_mode(std::uint64_t handle, RHIPresentMode mode) override;
    std::uint32_t acquire_next_image(std::uint64_t handle) override;
    void present(std::uint64_t handle) override;

    // Textures
    std::uint64_t create_texture(const RHITextureDescriptor& desc) override;
    void destroy_texture(std::uint64_t handle) override;
    void bind_texture(std::uint64_t handle, RHITextureDimension dimension, std::uint32_t slot) override;
    void unbind_texture(RHITextureDimension dimension, std::uint32_t slot) override;

    // Samplers
    std::uint64_t create_sampler(const RHISamplerDescriptor& desc, const char* debug_name) override;
    void destroy_sampler(std::uint64_t handle) override;
    void bind_sampler(std::uint64_t handle, std::uint32_t slot) override;

    // Shader modules, pipelines and generic bindings
    std::uint64_t create_shader_module(RHIShaderStage stage, const char* source, const char* debug_name) override;
    void destroy_shader_module(std::uint64_t handle) override;
    std::uint64_t create_pipeline(const RHIPipelineDescriptor& pipeline_descriptor) override;
    void destroy_pipeline(std::uint64_t handle) override;
    void bind_pipeline(std::uint64_t handle, const RHIPipelineDescriptor& pipeline_descriptor) override;
    void bind_vertex_buffer(std::uint32_t binding, std::uint64_t handle, std::size_t offset) override;
    void bind_index_buffer(std::uint64_t handle) override;
    void set_uniform(std::uint64_t pipeline, const char* name, RHIUniformType type, const void* data, std::uint32_t count) override;

    // Commands (Immediate for OpenGL)
    void begin_render_pass(const RHIRenderPassDescriptor& render_pass_descriptor) override;
    void end_render_pass() override;

    void set_viewport(const RHIViewport& viewport) override;
    void set_scissor(const RHIScissor& scissor) override;

    void draw(RHITopology topology, std::uint32_t vertex_count, std::uint32_t first_vertex, std::uint32_t instance_count) override;
    void draw_indexed(RHITopology topology, RHIIndexType index_type, std::uint32_t index_count, std::uint32_t first_index, std::int32_t base_vertex, std::uint32_t instance_count) override;
    void draw_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint64_t byte_offset) override;
    void draw_multi_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint32_t draw_count, std::uint32_t stride) override;

    void dispatch(std::uint32_t groups_x, std::uint32_t groups_y, std::uint32_t groups_z) override;
    void dispatch_indirect(std::uint64_t argument_buffer, std::uint64_t byte_offset) override;

    void copy_buffer(std::uint64_t source, std::uint64_t destination, std::uint64_t source_offset, std::uint64_t destination_offset, std::uint64_t size) override;
    void copy_texture(std::uint64_t source, std::uint64_t destination, RHITextureDimension dimension, std::uint32_t width, std::uint32_t height) override;

private:
    struct RenderTargetData
    {
        RHIRenderTargetDescriptor render_target_descriptor;
        std::uint32_t framebuffer = 0;
        std::vector<std::uint32_t> color_attachments;
        std::uint32_t depth_texture = 0;
        std::uint32_t depth_renderbuffer = 0;
    };

    struct SwapchainData
    {
        RHISwapchainDescriptor descriptor;
        bool image_acquired = false;
    };

    void build_render_target(RenderTargetData& target);
    void release_render_target_attachments(RenderTargetData& target, bool preserve_owned_depth = false);

    // Resources
    struct VertexArrayData
    {
        std::uint32_t array = 0;
        std::unordered_map<std::uint32_t, std::uint32_t> strides;
    };
    std::unordered_map<std::uint64_t, VertexArrayData> m_vertex_arrays;
    std::uint64_t m_cached_pipeline = 0;
    std::unordered_map<std::uint64_t, std::uint64_t> m_cached_buffers;
    struct TextureBinding
    {
        std::uint64_t handle;
        RHITextureDimension dimension;
    };
    std::unordered_map<std::uint32_t, TextureBinding> m_cached_textures;
    std::unordered_map<std::uint32_t, std::uint64_t> m_cached_samplers;
    std::unordered_map<std::uint64_t, std::unordered_map<std::string, int>> m_uniform_locations;
    std::unordered_map<std::uint64_t, RenderTargetData> m_render_targets;
    std::uint64_t m_next_render_target_handle = 1;
    std::unordered_map<std::uint64_t, SwapchainData> m_swapchains;
    std::uint64_t m_next_swapchain_handle = 1;

    // Capabilities and Operations
    RHICapabilities m_capabilities;
    std::uint64_t m_bound_graphics_pipeline = 0;
    std::vector<std::uint32_t> m_discard_attachments;
    bool m_previous_framebuffer_srgb = false;
    RHISurfaceDescriptor m_surface; // Borrowed platform window and context callbacks.
};

