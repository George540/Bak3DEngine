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
     * Backend GPU-owned framebuffer/rendertarget and its renderable attachments.
     * Ex: a GBuffer with color attachments, or the render view's framebuffer.
     */
    class RenderTarget
    {
    public:
        explicit RenderTarget(const RHIRenderTargetDescriptor& desc);
        RenderTarget(const RenderTarget&) = delete;
        RenderTarget(RenderTarget&& other) noexcept;
        ~RenderTarget();

        RenderTarget& operator=(const RenderTarget&) = delete;
        RenderTarget& operator=(RenderTarget&& other) noexcept;

        void resize(std::uint32_t width, std::uint32_t height);
        void resolve_to(const RenderTarget& destination) const;
        void bind_layer(std::uint32_t layer) const;

        std::uint64_t get_handle() const { return m_handle; }
        std::uint64_t get_color_attachment(std::uint32_t index = 0) const;
        RHITextureDimension get_color_attachment_dimension() const;
        std::uint64_t get_depth_attachment() const;
        RHITextureDimension get_depth_attachment_dimension() const;
        std::uint32_t get_width() const { return m_descriptor.width; }
        std::uint32_t get_height() const { return m_descriptor.height; }
        std::uint32_t get_sample_count() const { return m_descriptor.sample_count; }
        const RHIRenderTargetDescriptor& get_descriptor() const { return m_descriptor; }

    private:
        void reset();

        RHIRenderTargetDescriptor m_descriptor;
        std::uint64_t m_handle = 0;
    };
}
