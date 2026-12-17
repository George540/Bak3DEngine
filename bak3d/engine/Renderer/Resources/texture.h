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

#include <glad/glad.h>

#include "Common/resource_data.h"
#include "Renderer/renderer_resource.h"

/*
 * Decoded RGB8 pixel data for the 6 cubemap faces (+X, -X, +Y, -Y, +Z, -Z).
 */
struct CubemapImageData
{
    int width = 0;
    int height = 0;
    std::array<std::vector<unsigned char>, 6> faces;

    bool is_valid() const { return width > 0 && !faces[0].empty(); }
};

/**
 * GPU-bound resource and commands for texture units in the Renderer.
 */
class Texture2D : public RenderResource
{
public:
    explicit Texture2D(const TextureDescriptor& texture_descriptor);
    explicit Texture2D(const CubemapDescriptor& texture_descriptor);
    ~Texture2D() override;

    void bind(int unit_slot) const;
    static void unbind(int unit_slot = 0, GLenum target = GL_TEXTURE_2D);
    static void unbind_all(int slot_count);

    GLuint get_texture_id() const { return m_texture_id; }
    GLenum get_target() const { return m_target; }
    bool is_cubemap() const { return m_target == GL_TEXTURE_CUBE_MAP; }
    int get_width() const { return m_width; }
    int get_height() const { return m_height; }

    // Used mostly for the editor: +Z thumbnail for cubemaps, otherwise, the texture id itself
    GLuint get_preview_id() const { return m_preview_id ? m_preview_id : m_texture_id; }
private:
    GLuint m_texture_id = 0;
    GLuint m_preview_id = 0;
    GLenum m_target = GL_TEXTURE_2D;
    int m_width = 0;
    int m_height = 0;
};