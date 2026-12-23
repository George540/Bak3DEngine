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

#include <cassert>
#include <vector>

#include "Common/logger.h"

using namespace std;

// ============================================================================
// 2D image
// ============================================================================

Texture2D::Texture2D(const TextureDescriptor& texture_descriptor)
    : RenderResource(texture_descriptor.name, texture_descriptor.source_id)
    , m_width(texture_descriptor.width)
    , m_height(texture_descriptor.height)
{
    GLenum format;
    switch (texture_descriptor.channels)
    {
        case 1: format = GL_RED;  break;
        case 3: format = GL_RGB;  break;
        case 4: format = GL_RGBA; break;
        default:
            B3D_LOG_ERROR("Invalid texture format for texture %s (%d channels)", texture_descriptor.name.c_str(), texture_descriptor.channels);
            return;
    }

    const size_t expected_bytes = static_cast<size_t>(texture_descriptor.width) * texture_descriptor.height * texture_descriptor.channels;
    if (texture_descriptor.width <= 0 || texture_descriptor.height <= 0 || texture_descriptor.pixels.size() < expected_bytes)
    {
        B3D_LOG_ERROR("Texture %s has missing or truncated pixel data (%zu of %zu bytes)", texture_descriptor.name.c_str(), texture_descriptor.pixels.size(), expected_bytes);
        return;
    }

    glGenTextures(1, &m_texture_id);
    glBindTexture(GL_TEXTURE_2D, m_texture_id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, format, m_width, m_height, 0, format, GL_UNSIGNED_BYTE, texture_descriptor.pixels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glObjectLabel(GL_TEXTURE, m_texture_id, -1, texture_descriptor.name.c_str());
    glBindTexture(GL_TEXTURE_2D, 0);

    B3D_LOG_INFO("Texture %s uploaded with texture ID: %u", texture_descriptor.name.c_str(), m_texture_id);
}

// ============================================================================
// Cubemap
// ============================================================================

Texture2D::Texture2D(const CubemapDescriptor& texture_descriptor)
    : RenderResource(texture_descriptor.name, texture_descriptor.source_id)
    , m_target(GL_TEXTURE_CUBE_MAP)
    , m_width(texture_descriptor.face_size)
    , m_height(texture_descriptor.face_size)
{
    const size_t face_bytes = static_cast<size_t>(texture_descriptor.face_size) * texture_descriptor.face_size * 3;   // RGB8
    if (texture_descriptor.face_size <= 0 || ranges::any_of(texture_descriptor.faces, [face_bytes](const auto& f) { return f.size() < face_bytes; }))
    {
        B3D_LOG_ERROR("Cubemap %s has missing or truncated face data", texture_descriptor.name.c_str());
        return;
    }

    glGenTextures(1, &m_texture_id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_texture_id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (GLuint face = 0; face < 6; ++face)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8, m_width, m_height, 0, GL_RGB, GL_UNSIGNED_BYTE, texture_descriptor.faces[face].data());
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    glObjectLabel(GL_TEXTURE, m_texture_id, -1, texture_descriptor.name.c_str());
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    // For the cubemap's thumbnail
    const size_t row_bytes = static_cast<size_t>(m_width) * 3;
    vector<unsigned char> preview(row_bytes * m_height);
    for (int y = 0; y < m_height; ++y)
    {
        memcpy(preview.data() + y * row_bytes, texture_descriptor.faces[4].data() + (m_height - 1 - y) * row_bytes, row_bytes);
    }

    glGenTextures(1, &m_preview_id);
    glBindTexture(GL_TEXTURE_2D, m_preview_id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, m_width, m_height, 0, GL_RGB, GL_UNSIGNED_BYTE, preview.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    const string preview_label = texture_descriptor.name + "_Preview";
    glObjectLabel(GL_TEXTURE, m_preview_id, -1, preview_label.c_str());
    glBindTexture(GL_TEXTURE_2D, 0);

    B3D_LOG_INFO("Cubemap '%s' uploaded (%dx%d per face), texture ID: %u", texture_descriptor.name.c_str(), m_width, m_height, m_texture_id);
}

// ============================================================================
// Lifetime / binding
// ============================================================================

Texture2D::~Texture2D()
{
    if (m_texture_id != 0)
    {
        glDeleteTextures(1, &m_texture_id);
    }
    if (m_preview_id != 0)
    {
        glDeleteTextures(1, &m_preview_id);
    }
}

void Texture2D::bind(const int unit_slot) const
{
    assert(m_texture_id && "Binding an invalid texture");
    glActiveTexture(GL_TEXTURE0 + unit_slot);
    glBindTexture(m_target, m_texture_id);
}

void Texture2D::unbind(const int unit_slot, const GLenum target)
{
    glActiveTexture(GL_TEXTURE0 + unit_slot);
    glBindTexture(target, 0);
}

void Texture2D::unbind_all(const int slot_count)
{
    for (int i = 0; i < slot_count; i++)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}