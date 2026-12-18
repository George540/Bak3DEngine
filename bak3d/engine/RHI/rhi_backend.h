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
#include <string>

struct GLFWwindow;

enum class RHIBufferTarget : std::uint8_t
{
    Vertex,
    Index,
    Uniform,
    Storage,
    AtomicCounter,
    DrawIndirect,
    DispatchIndirect
};

enum class RHIBufferUsage : std::uint8_t
{
    Static,
    Dynamic,
    Stream
};

enum class RHIBarrier : std::uint8_t
{
    StorageBuffer
};

enum class RHIBackendType
{
    OpenGL,
    D3D12,
    D3D11,
    Vulkan,
    Metal4
};

struct RHICapabilities
{
    std::string device_name;
    int api_major = 0;
    int api_minor = 0;
    int max_compute_work_group_count[3] = {};
    int max_compute_work_group_size[3] = {};
    int max_compute_work_group_invocations = 0;
    int max_geometry_output_vertices = 0;
    int max_geometry_output_components = 0;
    int max_geometry_shader_invocations = 0;
};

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

    virtual bool initialize(GLFWwindow* window) = 0;
    virtual void shutdown() = 0;

    virtual RHIBackendType get_type() const = 0;
    virtual const RHICapabilities& get_capabilities() const = 0;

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

    static void set_active(RHIBackend* backend);
    static RHIBackend& active();

protected:
    RHIBackend() = default;

private:
    static RHIBackend* s_active_backend;
};
