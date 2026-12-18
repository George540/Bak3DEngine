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

#include "buffer.h"

namespace RHI
{
    /**
     * Abstract buffer class for data-oriented buffer objects, that use binding points.
     * Accessed via arbitrary user-defined layouts (std140/std430).
     */
    class DataBuffer : public Buffer
    {
    public:
        DataBuffer(RHIBufferTarget target, std::size_t size, const void* data, std::uint32_t binding, RHIBufferUsage usage = RHIBufferUsage::Static)
            : Buffer(target, size, data, usage), m_binding(binding) {}

        void bind_to_binding_point(std::uint32_t binding) const;

    protected:
        std::uint32_t m_binding;
    };

    /**
     * An extremely fast and lightweight read-only GPU memory buffer for storing constant variables shared across multiple shaders.
     * Its capacity is small (16-64KB) and data are strictly structured using std140, typically in vec4 format.
     */
    class UniformBuffer : public DataBuffer
    {
    public:
        UniformBuffer(std::size_t size, const void* data, std::uint32_t binding, RHIBufferUsage usage = RHIBufferUsage::Static);
    };

    /**
     * Shader Storage Buffer Object. No 64KB cap like UBOs and have both read and write access.
     * Supports arbitrarily large buffers and variable-length arrays (unlike constant vec4 format).
     * Used for large draw data, such as particles, materials and other.
     */
    class ShaderStorageBuffer : public DataBuffer
    {
    public:
        ShaderStorageBuffer(std::size_t size, const void* data, std::uint32_t binding, RHIBufferUsage usage = RHIBufferUsage::Dynamic);

        void reset() const;
    };

    /**
     * A thread-safe, specialized buffer that is race-free across all GPU cores.
     * Stores atomic 32-bit integers (uint) that is hardware optimized.
     * Faster operations than a standard Shader Storage Buffer.
     */
    class AtomicCounterBuffer : public DataBuffer
    {
    public:
        explicit AtomicCounterBuffer(std::uint32_t binding, RHIBufferUsage usage = RHIBufferUsage::Dynamic);

        void set_counter(std::uint32_t value = 0) const;
        std::uint32_t read_counter() const;
    };
}
