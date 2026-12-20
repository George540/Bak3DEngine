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

#include "render_target.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RenderTarget::RenderTarget(const RHIRenderTargetDescriptor& desc) : m_descriptor(desc)
    {
        if (desc.width == 0 || desc.height == 0)
            throw std::invalid_argument("Render target dimensions must be non-zero.");
        if (desc.sample_count == 0)
            throw std::invalid_argument("Render target sample count must be non-zero.");
        if (desc.depth_type == RHIDepthAttachmentType::SharedTexture && desc.shared_depth_target == 0)
            throw std::invalid_argument("A shared-depth render target requires a source render target.");

        m_handle = RHIBackend::active().create_render_target(desc);
        if (!m_handle) throw std::runtime_error("Backend failed to create render target.");
    }

    RenderTarget::RenderTarget(RenderTarget&& other) noexcept : m_descriptor(std::move(other.m_descriptor)), m_handle(std::exchange(other.m_handle, 0))
    {
    }

    RenderTarget::~RenderTarget()
    {
        reset();
    }

    RenderTarget& RenderTarget::operator=(RenderTarget&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_descriptor = std::move(other.m_descriptor);
            m_handle = std::exchange(other.m_handle, 0);
        }
        return *this;
    }

    void RenderTarget::resize(const std::uint32_t width, const std::uint32_t height)
    {
        if (width == 0 || height == 0) throw std::invalid_argument("Render target dimensions must be non-zero.");
        if (m_handle && (m_descriptor.width != width || m_descriptor.height != height))
        {
            RHIBackend::active().resize_render_target(m_handle, width, height);
            m_descriptor.width = width;
            m_descriptor.height = height;
        }
    }

    void RenderTarget::resolve_to(const RenderTarget& destination) const
    {
        if (!m_handle || !destination.m_handle) throw std::logic_error("Cannot resolve an invalid render target.");
        if (m_descriptor.width != destination.m_descriptor.width || m_descriptor.height != destination.m_descriptor.height)
            throw std::invalid_argument("Render targets must have matching dimensions for resolve.");
        RHIBackend::active().resolve_render_target(m_handle, destination.m_handle, m_descriptor.width, m_descriptor.height);
    }

    void RenderTarget::bind_layer(const std::uint32_t layer) const
    {
        if (!m_handle) throw std::logic_error("Cannot bind a layer on an invalid render target.");
        RHIBackend::active().bind_render_target_layer(m_handle, layer);
    }

    std::uint64_t RenderTarget::get_color_attachment(const std::uint32_t index) const
    {
        return RHIBackend::active().get_render_target_color_attachment(m_handle, index);
    }

    RHITextureDimension RenderTarget::get_color_attachment_dimension() const
    {
        return m_descriptor.sample_count > 1 ? RHITextureDimension::Texture2DMultisample : RHITextureDimension::Texture2D;
    }

    std::uint64_t RenderTarget::get_depth_attachment() const
    {
        return RHIBackend::active().get_render_target_depth_attachment(m_handle);
    }

    RHITextureDimension RenderTarget::get_depth_attachment_dimension() const
    {
        switch (m_descriptor.depth_type)
        {
            case RHIDepthAttachmentType::Texture2D: return RHITextureDimension::Texture2D; 
            case RHIDepthAttachmentType::Texture2DArray: return RHITextureDimension::Texture2DArray;
            case RHIDepthAttachmentType::CubeArray: return RHITextureDimension::CubeArray;
            case RHIDepthAttachmentType::SharedTexture: return RHITextureDimension::Texture2D;
            case RHIDepthAttachmentType::None:
            default: throw std::logic_error("Render target does not expose a sampleable depth texture.");
        }
    }

    void RenderTarget::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().retire_resource(RHIRetiredResourceType::RenderTarget, m_handle);
            m_handle = 0;
        }
    }
}
