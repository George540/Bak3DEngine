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

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "pipeline.h"
#include "RHI/Backends/rhi_backend.h"

namespace RHI
{
    /**
     * Collect and bind slotted data (buffers, samplers, uniforms) and apply them through backend to the shaders.
     * Basically set data to the GPU.
     */
    class RHIResourceBindings
    {
    public:
        // Immediate-mode value copies of tightly packed data (floats, ints, matrices, vectors)
        void set_uniform(const std::string& name, RHIUniformType type, const void* data, std::uint32_t count = 1);
        void set_buffer(std::uint32_t slot, std::uint64_t handle, RHIBufferTarget target);
        void set_texture(std::uint32_t slot, std::uint64_t texture, RHITextureDimension dimension, std::uint64_t sampler = 0);

        void clear();
        void apply(const RHIPipeline& pipeline) const;

    private:
        friend class RHIDescriptorCache;
        // Binding structures for slotting different data into the shader modules
        struct BufferBinding
        {
            std::uint32_t slot;
            std::uint64_t handle;
            RHIBufferTarget target;
            bool operator==(const BufferBinding&) const = default;
        };

        struct TextureBinding
        {
            std::uint32_t slot;
            std::uint64_t texture;
            std::uint64_t sampler;
            RHITextureDimension dimension;
            bool operator==(const TextureBinding&) const = default;
        };

        struct UniformValue
        {
            std::string name;
            RHIUniformType type;
            std::uint32_t count;
            std::vector<std::byte> bytes;
            bool operator==(const UniformValue&) const = default;
        };

        bool operator==(const RHIResourceBindings&) const = default;

        std::vector<BufferBinding> m_buffers;
        std::vector<TextureBinding> m_textures;
        std::vector<UniformValue> m_uniforms;
    };
}
