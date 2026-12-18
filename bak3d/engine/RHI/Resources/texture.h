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
     * GPU-bound resource and commands for texture resources.
     */
    class RHITexture
    {
    public:
        explicit RHITexture(const RHITextureDescriptor& texture_descriptor);
        RHITexture(const RHITexture&) = delete;
        RHITexture(RHITexture&& other) noexcept;\

        ~RHITexture();
        
        RHITexture& operator=(const RHITexture&) = delete;
        RHITexture& operator=(RHITexture&& other) noexcept;

        void bind(std::uint32_t slot) const;
        static void unbind(RHITextureDimension dimension, std::uint32_t slot = 0);

        std::uint64_t get_handle() const { return m_handle; }
        RHITextureDimension get_dimension() const { return m_dimension; }
        std::uint32_t get_width() const { return m_width; }
        std::uint32_t get_height() const { return m_height; }

    private:
        void reset();

        std::uint64_t m_handle = 0;
        RHITextureDimension m_dimension = RHITextureDimension::Texture2D;
        std::uint32_t m_width = 0;
        std::uint32_t m_height = 0;
    };
}
