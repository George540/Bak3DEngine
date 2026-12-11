#include "renderer_adapter.h"

#include <algorithm>

RenderView RendererAdapter::make_render_view(const Camera& camera, const std::uint32_t viewport_width, const std::uint32_t viewport_height)
{
    const std::uint32_t safe_width = std::max(viewport_width, 1u);
    const std::uint32_t safe_height = std::max(viewport_height, 1u);
    const float aspect_ratio = static_cast<float>(safe_width) / static_cast<float>(safe_height);

    return {
        .view = camera.get_view_matrix(),
        .projection = camera.get_projection_matrix(aspect_ratio),
        .position = camera.get_camera_position(),
        .near_plane = camera.get_near_plane(),
        .far_plane = camera.get_far_plane(),
        .viewport_width = safe_width,
        .viewport_height = safe_height
    };
}
