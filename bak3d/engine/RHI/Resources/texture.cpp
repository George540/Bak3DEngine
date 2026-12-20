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

#include "texture.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RHITexture::RHITexture(const RHITextureDescriptor& texture_descriptor) :
        m_dimension(texture_descriptor.dimension),
        m_width(texture_descriptor.width),
        m_height(texture_descriptor.height)
    {
        if (texture_descriptor.dimension == RHITextureDimension::Texture2DMultisample)
        {
            throw std::invalid_argument("Multisample textures are created through a render-target descriptor.");
        }

        const bool cube_dimension = texture_descriptor.dimension == RHITextureDimension::Cube || texture_descriptor.dimension == RHITextureDimension::CubeArray;
        const bool array_dimension = texture_descriptor.dimension == RHITextureDimension::Texture2DArray || texture_descriptor.dimension == RHITextureDimension::CubeArray;
        if (texture_descriptor.width == 0
            || texture_descriptor.height == 0
            || (cube_dimension && texture_descriptor.width != texture_descriptor.height)
            || (array_dimension && texture_descriptor.layer_count == 0))
        {
            throw std::invalid_argument("Texture dimensions must be non-zero, cube textures square, and array layer counts non-zero.");
        }

        const std::size_t components = texture_component_count(texture_descriptor.format);
        if (!components || (texture_descriptor.data_type != RHIPixelDataType::UInt8 && texture_descriptor.data_type != RHIPixelDataType::Float32))
        {
            throw std::invalid_argument("Invalid texture format or pixel data type.");
        }
        const std::size_t pixel_size = components * (texture_descriptor.data_type == RHIPixelDataType::Float32 ? sizeof(float) : sizeof(std::uint8_t));

        const std::size_t expected_bytes = static_cast<std::size_t>(texture_descriptor.width) * texture_descriptor.height * pixel_size;
        if (texture_descriptor.dimension == RHITextureDimension::Cube)
        {
            if (texture_descriptor.cube_face_size < expected_bytes)
            {
                throw std::invalid_argument("Cubemap face data is smaller than the declared dimensions and format.");
            }
            for (const auto* face : texture_descriptor.cube_faces)
            {
                if (!face)
                {
                    throw std::invalid_argument("All six cubemap faces must provide pixel data.");
                }
            }
        }
        else if (array_dimension && texture_descriptor.data)
        {
            throw std::invalid_argument("Array textures are currently allocated without initial pixel data.");
        }
        else if (texture_descriptor.dimension == RHITextureDimension::Texture2D && texture_descriptor.data && texture_descriptor.data_size < expected_bytes)
        {
            throw std::invalid_argument("Texture pixel data is smaller than the declared dimensions and format.");
        }

        m_handle = RHIBackend::active().create_texture(texture_descriptor);
        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create texture.");
        }
    }

    RHITexture::RHITexture(RHITexture&& other) noexcept :
        m_handle(std::exchange(other.m_handle, 0)),
        m_dimension(other.m_dimension),
        m_width(other.m_width),
        m_height(other.m_height)
    {
    }

    RHITexture::~RHITexture()
    {
        reset();
    }

    RHITexture& RHITexture::operator=(RHITexture&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_handle = std::exchange(other.m_handle, 0);
            m_dimension = other.m_dimension;
            m_width = other.m_width;
            m_height = other.m_height;
        }
        return *this;
    }

    void RHITexture::bind(const std::uint32_t slot) const
    {
        RHIBackend::active().bind_texture(m_handle, m_dimension, slot);
    }

    void RHITexture::unbind(const RHITextureDimension dimension, const std::uint32_t slot)
    {
        RHIBackend::active().unbind_texture(dimension, slot);
    }

    void RHITexture::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().retire_resource(RHIRetiredResourceType::Texture, m_handle);
            m_handle = 0;
        }
    }
}
