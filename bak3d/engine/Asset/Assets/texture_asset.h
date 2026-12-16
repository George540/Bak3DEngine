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

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "Asset/asset.h"

enum class TextureKind : uint8_t { Image, Editor, Cubemap };

/**
 * Asset definition for a texture resource, which could be a 2D, 3D, cubemap or icon texture.
 * See definition files for types of texture files supported by the engine.
 */
class TextureAsset : public Asset
{
public:
    TextureAsset(const std::string& path, const std::string& file_name, TextureKind kind = TextureKind::Image);
    ~TextureAsset() override = default;

    bool is_valid() const { return m_width > 0; }
    bool is_cubemap() const { return m_kind == TextureKind::Cubemap; }
    bool is_editor_texture() const { return m_kind == TextureKind::Editor; } // hidden from pickers and the asset panel
    int get_width() const { return m_width; } // cubemap: use face size instead
    int get_height() const { return m_height; }
    int get_channels() const { return m_channels; } // cubemap always has 3 channels

    std::span<const uint8_t> get_pixels() const { return m_pixels; }
    std::span<const uint8_t> get_face(const size_t i) const { return m_faces[i]; }
    void release_cpu_data() { m_pixels = {}; for (auto& f : m_faces) f = {}; } // optional after upload

private:
    void load_cubemap(const std::string& path);

    TextureKind m_kind;
    int m_width = 0, m_height = 0, m_channels = 0;
    std::vector<uint8_t> m_pixels;
    std::array<std::vector<uint8_t>, 6> m_faces;
};
