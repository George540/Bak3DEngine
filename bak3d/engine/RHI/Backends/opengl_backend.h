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

#include "rhi_backend.h"

/**
 * OpenGL RHI backend. OpenGL is much simpler and is immediate-mode.
 * OpenGL compiles shaders into a GL shader object and links shaders into a program
 * and applies state when pipeline is bound.
 */
class OpenGLBackend final : public RHIBackend
{
public:
    bool initialize(GLFWwindow* window) override;
    void shutdown() override;

    RHIBackendType get_type() const override { return RHIBackendType::OpenGL; }
    const RHICapabilities& get_capabilities() const override { return m_capabilities; }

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
    std::uint64_t create_pipeline(const RHIPipelineDescriptor& desc) override;
    void destroy_pipeline(std::uint64_t handle) override;
    void bind_pipeline(std::uint64_t handle, const RHIPipelineDescriptor& desc) override;
    void set_uniform(std::uint64_t pipeline, const char* name, RHIUniformType type, const void* data, std::uint32_t count) override;

private:
    RHICapabilities m_capabilities;
};
