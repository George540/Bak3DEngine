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

#include "Asset/Assets/material_asset.h"
#include "Asset/Assets/mesh_asset.h"
#include "Asset/Assets/shader_asset.h"
#include "Asset/Assets/texture_asset.h"
#include "Renderer/renderer_descriptors.h"

#include "Scene/Objects/camera.h"
#include "Scene/Objects/light.h"

/**
 * Rendering Adapter for the Core side of the engine with the independent Renderer.
 * Data are being processed into the Renderer using stubs, proxies and descriptors to save on overhead and high-coupling.
 */
class RendererAdapter
{
public:
    // Scene to Renderer
    static RenderView make_render_view(const Camera& camera, std::uint32_t viewport_width, std::uint32_t viewport_height);
    static std::vector<RenderLight> make_render_lights(const std::vector<Light*>& lights);

    // Asset to Renderer (using the asset uploader)
    static ShaderDescriptor make_shader_descriptor(const ShaderAsset& shader_asset);
    static TextureDescriptor make_texture_descriptor(const TextureAsset& texture_asset);
    static CubemapDescriptor make_cubemap_descriptor(const TextureAsset& cubemap_asset);
    static MaterialDescriptor make_material_descriptor(const MaterialAsset& material_asset);
    static MeshDescriptor make_mesh_descriptor(const MeshAsset& model_asset);
private:
    static RenderLight make_render_light(const Light& light);
};
