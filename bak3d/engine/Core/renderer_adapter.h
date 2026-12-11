#pragma once

#include "Renderer/renderer_descriptors.h"

#include "Scene/Objects/camera.h"

/**
 * Rendering Adapter for the Core side of the engine with the independent Renderer.
 * Data are being processed into the Renderer using stubs, proxies and descriptors to save on overhead and high-coupling.
 */

class RendererAdapter
{
public:
    static RenderView make_render_view(const Camera& camera, std::uint32_t viewport_width, std::uint32_t viewport_height);
};
