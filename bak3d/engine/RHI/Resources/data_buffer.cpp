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

#include "data_buffer.h"

#include <stdexcept>

#include "Common/logger.h"

namespace RHI
{
    void DataBuffer::bind_to_binding_point(const std::uint32_t binding) const
    {
        RHIBackend::active().bind_buffer_at(m_handle, m_target, binding);
    }

    UniformBuffer::UniformBuffer(const std::size_t size, const void* data, const std::uint32_t binding, const RHIBufferUsage usage)
        : DataBuffer(RHIBufferTarget::Uniform, size, data, binding, usage)
    {
        bind_to_binding_point(binding);
        B3D_LOG_INFO("Uniform Buffer enabled at binding %u.", binding);
    }

    ShaderStorageBuffer::ShaderStorageBuffer(const std::size_t size, const void* data, const std::uint32_t binding, const RHIBufferUsage usage)
        : DataBuffer(RHIBufferTarget::Storage, size, data, binding, usage)
    {
        bind_to_binding_point(binding);
        B3D_LOG_INFO("Storage Buffer enabled: %zu bytes at binding %u.", size, binding);
    }

    void ShaderStorageBuffer::reset() const
    {
        RHIBackend::active().clear_storage_buffer(m_handle);
    }

    AtomicCounterBuffer::AtomicCounterBuffer(const std::uint32_t binding, const RHIBufferUsage usage)
        : DataBuffer(RHIBufferTarget::AtomicCounter, sizeof(std::uint32_t), nullptr, binding, usage)
    {
        set_counter(0);
        bind_to_binding_point(binding);
        B3D_LOG_INFO("Atomic Counter Buffer created at binding %u.", binding);
    }

    void AtomicCounterBuffer::set_counter(const std::uint32_t value) const
    {
        if (!RHIBackend::active().write_atomic_counter(m_handle, value))
        {
            throw std::runtime_error("Failed to write atomic counter buffer.");
        }
    }

    std::uint32_t AtomicCounterBuffer::read_counter() const
    {
        std::uint32_t value = 0;
        if (!RHIBackend::active().read_atomic_counter(m_handle, value))
        {
            throw std::runtime_error("Failed to read atomic counter buffer.");
        }
        return value;
    }
}
