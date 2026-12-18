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

#include <string>

#include "Common/shared_ref.h"

/**
 * GPU-owned resource version of an entity used by the Renderer.
 */
class RenderResource
{
public:
    virtual ~RenderResource() = default;
    RenderResource(const RenderResource&) = delete;
    RenderResource& operator=(const RenderResource&) = delete;
    const std::string& get_object_name() const { return m_name; }
    uint32_t get_source_id() const { return m_source_id; }

protected:
    RenderResource(std::string name, const uint32_t source_id) : m_name(std::move(name)), m_source_id(source_id) {}

private:
    std::string m_name;
    uint32_t m_source_id;
};

class Shader;
class Texture2D;
class MaterialModule;
class PrimitiveData;

using ShaderRef = SharedResourceRef<Shader>;
using TextureRef = SharedResourceRef<Texture2D>;
using MaterialRef = SharedResourceRef<MaterialModule>;
using MeshRef = SharedResourceRef<PrimitiveData>;
