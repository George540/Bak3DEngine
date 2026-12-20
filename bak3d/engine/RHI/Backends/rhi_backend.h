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

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "RHI/rhi_definitions.h"

using namespace RHI;

/**
 * The Render Hardware Interface module. An abstraction layer that handles all Graphics API at once.
 * GPU operations are expressed in backend-neutral terms.
 * Return values must be a common RHI handle (like an ID) and not an API object.
 */
class RHIBackend
{
public:
    virtual ~RHIBackend() = default;
    RHIBackend(const RHIBackend&) = delete;
    RHIBackend& operator=(const RHIBackend&) = delete;

    virtual bool initialize(const RHISurfaceDescriptor& surface) = 0;
    virtual void shutdown() = 0;

    virtual RHIBackendType get_type() const = 0;
    virtual const RHICapabilities& get_capabilities() const = 0;

    // Synchronization Processing
    virtual void invalidate_state_cache() = 0;
    virtual std::uint64_t create_fence() = 0;
    virtual RHIFenceStatus wait_fence(std::uint64_t fence, std::uint64_t timeout_ns) = 0;
    virtual void destroy_fence(std::uint64_t fence) = 0;
    virtual void wait_idle() = 0;
    virtual std::vector<RHIBindingRequirement> reflect_bindings(std::uint64_t pipeline) = 0;

    // (To be) Render-thread only. Collect after commands have been submitted.
    void retire_resource(RHIRetiredResourceType type, std::uint64_t handle);
    void collect_garbage();
    void drain_garbage();
    std::uint64_t resource_epoch() const { return m_resource_epoch; }

    // GPU resource operations
    virtual std::uint64_t create_buffer(RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage, const char* debug_name) = 0;
    virtual void destroy_buffer(std::uint64_t handle) = 0;
    virtual void bind_buffer(std::uint64_t handle, RHIBufferTarget target) = 0;
    virtual void unbind_buffer(RHIBufferTarget target) = 0;
    virtual void replace_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage) = 0;
    virtual void update_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t offset, std::size_t size, const void* data) = 0;
    virtual void bind_buffer_at(std::uint64_t handle, RHIBufferTarget target, std::uint32_t binding) = 0;
    virtual void clear_storage_buffer(std::uint64_t handle) = 0;
    virtual bool write_atomic_counter(std::uint64_t handle, std::uint32_t value) = 0;
    virtual bool read_atomic_counter(std::uint64_t handle, std::uint32_t& value) = 0;
    virtual void insert_barrier(RHIBarrier barrier) = 0;
    virtual void transition_resource(std::uint64_t handle, RHIResourceKind kind, RHIResourceState before, RHIResourceState after) = 0;

    // Render Targets
    virtual std::uint64_t create_render_target(const RHIRenderTargetDescriptor& desc) = 0;
    virtual void destroy_render_target(std::uint64_t handle) = 0;
    virtual void resize_render_target(std::uint64_t handle, std::uint32_t width, std::uint32_t height) = 0;
    virtual std::uint64_t get_render_target_color_attachment(std::uint64_t handle, std::uint32_t index) const = 0;
    virtual std::uint64_t get_render_target_depth_attachment(std::uint64_t handle) const = 0;
    virtual void resolve_render_target(std::uint64_t source, std::uint64_t destination, std::uint32_t width, std::uint32_t height) = 0;
    virtual void bind_render_target_layer(std::uint64_t handle, std::uint32_t layer) = 0;

    // Presentation (GL maps this to the window's default framebuffer and buffer swap).
    virtual std::uint64_t create_swapchain(const RHISwapchainDescriptor& desc) = 0;
    virtual void destroy_swapchain(std::uint64_t handle) = 0;
    virtual void resize_swapchain(std::uint64_t handle, std::uint32_t width, std::uint32_t height) = 0;
    virtual void set_swapchain_present_mode(std::uint64_t handle, RHIPresentMode mode) = 0;
    virtual std::uint32_t acquire_next_image(std::uint64_t handle) = 0;
    virtual void present(std::uint64_t handle) = 0;

    // Texture operations
    virtual std::uint64_t create_texture(const RHITextureDescriptor& desc) = 0;
    virtual void destroy_texture(std::uint64_t handle) = 0;
    virtual void bind_texture(std::uint64_t handle, RHITextureDimension dimension, std::uint32_t slot) = 0;
    virtual void unbind_texture(RHITextureDimension dimension, std::uint32_t slot) = 0;
    virtual std::uint64_t create_sampler(const RHISamplerDescriptor& desc, const char* debug_name) = 0;
    virtual void destroy_sampler(std::uint64_t handle) = 0;
    virtual void bind_sampler(std::uint64_t handle, std::uint32_t slot) = 0;

    // Shader Modules and Pipeline State
    virtual std::uint64_t create_shader_module(RHIShaderStage stage, const char* source, const char* debug_name) = 0;
    virtual void destroy_shader_module(std::uint64_t handle) = 0;
    virtual std::uint64_t create_pipeline(const RHIPipelineDescriptor& desc) = 0;
    virtual void destroy_pipeline(std::uint64_t handle) = 0;
    virtual void bind_pipeline(std::uint64_t handle, const RHIPipelineDescriptor& desc) = 0;
    virtual void bind_vertex_buffer(std::uint32_t binding, std::uint64_t handle, std::size_t offset) = 0;
    virtual void bind_index_buffer(std::uint64_t handle) = 0;
    virtual void set_uniform(std::uint64_t pipeline, const char* name, RHIUniformType type, const void* data, std::uint32_t count) = 0;

    // Command operations;
    // - Immediate backends execute here (ex: OpenGL)
    // - Deferred backends record them (ex: Vulkan, D3D12)
    virtual void begin_render_pass(const RHIRenderPassDescriptor& desc) = 0;
    virtual void end_render_pass() = 0;
    virtual void set_viewport(const RHIViewport& viewport) = 0;
    virtual void set_scissor(const RHIScissor& scissor) = 0;
    virtual void draw(RHITopology topology, std::uint32_t vertex_count, std::uint32_t first_vertex, std::uint32_t instance_count) = 0;
    virtual void draw_indexed(RHITopology topology, RHIIndexType index_type, std::uint32_t index_count, std::uint32_t first_index, std::int32_t base_vertex, std::uint32_t instance_count) = 0;
    virtual void draw_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint64_t byte_offset) = 0;
    virtual void draw_multi_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint32_t draw_count, std::uint32_t stride) = 0;
    virtual void dispatch(std::uint32_t groups_x, std::uint32_t groups_y, std::uint32_t groups_z) = 0;
    virtual void dispatch_indirect(std::uint64_t argument_buffer, std::uint64_t byte_offset) = 0;
    virtual void copy_buffer(std::uint64_t source, std::uint64_t destination, std::uint64_t source_offset, std::uint64_t destination_offset, std::uint64_t size) = 0;
    virtual void copy_texture(std::uint64_t source, std::uint64_t destination, RHITextureDimension dimension, std::uint32_t width, std::uint32_t height) = 0;

    static void set_active(RHIBackend* backend) { s_active_backend = backend; };
    static RHIBackend& active() { if (!s_active_backend) { throw std::runtime_error("No active RHI backend."); } return *s_active_backend;};

protected:
    RHIBackend() = default;

private:
    struct RetiredResource { RHIRetiredResourceType type; std::uint64_t handle; };
    struct RetirementBatch { std::uint64_t fence; std::vector<RetiredResource> resources; };
    void destroy_retired(const RetiredResource& resource);
    std::vector<RetiredResource> m_pending_retirements;
    std::vector<RetirementBatch> m_retirement_batches;
    std::uint64_t m_resource_epoch = 0;
    inline static RHIBackend* s_active_backend = nullptr;
};
