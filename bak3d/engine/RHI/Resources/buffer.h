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

#include "RHI/Backends/rhi_backend.h"

namespace RHI
{
    /**
     * Base class for buffer objects that contains data to be passed to the GPU.
     */
    class Buffer
    {
    public:
        Buffer(RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage, const char* debug_name = nullptr);
        virtual ~Buffer();
        Buffer(const Buffer&) = delete;

        Buffer& operator=(const Buffer&) = delete;

        void bind() const;
        void unbind() const;
        void bind_buffer_data(const void* data, std::size_t size);
        void bind_buffer_sub_data(const void* data, std::size_t size, std::size_t offset);

        std::size_t get_size() const { return m_size; }
        std::uint64_t get_handle() const { return m_handle; }
        RHIBufferTarget get_target() const { return m_target; }

        static void insert_memory_barrier(RHIBarrier barrier);

    protected:
        RHIBufferTarget m_target;
        std::size_t m_size;
        RHIBufferUsage m_usage;
        std::uint64_t m_handle = 0;
    };

    /**
     * Buffer subclass for storing array buffer data
     */
    class VertexBuffer : public Buffer
    {
    public:
        VertexBuffer(std::size_t size, const void* data, RHIBufferUsage usage = RHIBufferUsage::Static)
            : Buffer(RHIBufferTarget::Vertex, size, data, usage) {}
    };

    /**
     * Buffer subclass for storing element buffer data
     */
    class ElementBuffer : public Buffer
    {
    public:
        ElementBuffer(std::size_t size, const void* data, RHIBufferUsage usage = RHIBufferUsage::Static)
            : Buffer(RHIBufferTarget::Index, size, data, usage) {}
    };

    /**
     * Buffer subclass for storing instanced buffer data for instanced objects
     */
    class InstanceBuffer : public Buffer
    {
    public:
        InstanceBuffer(std::size_t size, const void* data, RHIBufferUsage usage = RHIBufferUsage::Static)
            : Buffer(RHIBufferTarget::Vertex, size, data, usage) {}

        void set_size(std::size_t size) { m_size = size; }
    };
}
