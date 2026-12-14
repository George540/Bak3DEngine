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
    static RenderView make_render_view(const Camera& camera, std::uint32_t viewport_width, std::uint32_t viewport_height);
    static std::vector<RenderLight> make_render_lights(const std::vector<Light*>& lights);
private:
    static RenderLight make_render_light(const Light& light);
};
