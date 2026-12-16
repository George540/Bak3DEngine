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

#define STB_IMAGE_IMPLEMENTATION

#include "texture_asset.h"

#include "stb_image.h"
#include <cstring>
#include "Common/logger.h"

using namespace std;

TextureAsset::TextureAsset(const string& path, const string& file_name, const TextureKind kind) : Asset(path, file_name), m_kind(kind)
{
    if (kind == TextureKind::Cubemap)
    {
        load_cubemap(path);
        return;
    }

    stbi_set_flip_vertically_on_load(true);
    uint8_t* data = stbi_load(path.c_str(), &m_width, &m_height, &m_channels, 0);
    if (!data)
    {
        B3D_LOG_ERROR("Texture failed to load at path: %s", path.c_str());
        m_width = m_height = 0;
        return;
    }

    m_pixels.assign(data, data + static_cast<size_t>(m_width) * m_height * m_channels);

    stbi_image_free(data);

    B3D_LOG_INFO("Texture %s loaded (%dx%d, %d ch)", file_name.c_str(), m_width, m_height, m_channels);
}

void TextureAsset::load_cubemap(const string& path)
{
    struct Layout
    {
        int columns;
        int rows;
        array<pair<int, int>, 6> cells;
    }; // (column,row) per face: +X -X +Y -Y +Z -Z

    static constexpr Layout HORIZONTAL_CROSS = { .columns = 4, .rows = 3, .cells = {{ {2,1}, {0,1}, {1,0}, {1,2}, {1,1}, {3,1} }} };
    static constexpr Layout VERTICAL_CROSS = { .columns = 3, .rows = 4, .cells = {{ {2,1}, {0,1}, {1,0}, {1,2}, {1,1}, {1,3} }} };
    static constexpr Layout HORIZONTAL_STRIP = { .columns = 6, .rows = 1, .cells = {{ {0,0}, {1,0}, {2,0}, {3,0}, {4,0}, {5,0} }} };
    static constexpr Layout VERTICAL_STRIP = { .columns = 1, .rows = 6, .cells = {{ {0,0}, {0,1}, {0,2}, {0,3}, {0,4}, {0,5} }} };

    stbi_set_flip_vertically_on_load(false);

    int width = 0, height = 0, channels = 0;
    unsigned char* source = stbi_load(path.c_str(), &width, &height, &channels, 3); // force RGB
    if (!source)
    {
        B3D_LOG_ERROR("Failed to load cubemap image: %s", path.c_str());
        return;
    }

    const Layout* layout = nullptr;
    if (width * 3 == height * 4)
        layout = &HORIZONTAL_CROSS;
    else if (width * 4 == height * 3)
        layout = &VERTICAL_CROSS;
    else if (width == height * 6)
        layout = &HORIZONTAL_STRIP;
    else if (height == width * 6)
        layout = &VERTICAL_STRIP;

    if (!layout || width % layout->columns != 0 || height % layout->rows != 0)
    {
        B3D_LOG_ERROR("Unsupported cubemap layout (%dx%d) for %s. Expected 4:3, 3:4, 6:1 or 1:6.", width, height, path.c_str());
        stbi_image_free(source);
        return;
    }

    const int face_size = width / layout->columns;
    if (face_size != height / layout->rows)
    {
        B3D_LOG_ERROR("Cubemap cells are not square in %s.", path.c_str());
        stbi_image_free(source);
        return;
    }

    const size_t row_bytes = static_cast<size_t>(face_size) * 3;
    for (size_t face = 0; face < 6; ++face)
    {
        const auto [column, row] = layout->cells[face];
        m_faces[face].resize(row_bytes * face_size);
        for (int y = 0; y < face_size; ++y)
        {
            const unsigned char* src = source + (static_cast<size_t>(row * face_size + y) * width + static_cast<size_t>(column) * face_size) * 3;
            memcpy(m_faces[face].data() + y * row_bytes, src, row_bytes);
        }
    }

    stbi_image_free(source);

    m_width = m_height = face_size;
    m_channels = 3;
}
