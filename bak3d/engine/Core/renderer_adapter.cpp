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

#include "renderer_adapter.h"

#include <algorithm>

using namespace std;

RenderView RendererAdapter::make_render_view(const Camera& camera, const uint32_t viewport_width, const uint32_t viewport_height)
{
    const uint32_t safe_width = max(viewport_width, 1u);
    const uint32_t safe_height = max(viewport_height, 1u);
    const float aspect_ratio = static_cast<float>(safe_width) / static_cast<float>(safe_height);

    return {
        .view = camera.get_view_matrix(),
        .projection = camera.get_projection_matrix(aspect_ratio),
        .position = camera.get_camera_position(),
        .near_plane = camera.get_near_plane(),
        .far_plane = camera.get_far_plane(),
        .fov_degrees = camera.get_fov(),
        .viewport_width = safe_width,
        .viewport_height = safe_height
    };
}

RenderLight RendererAdapter::make_render_light(const Light& light)
{
    const float inner_angle = light.get_cone_angle_inner_cutoff() + light.get_cone_size();
    const float outer_angle = light.get_cone_angle_outer_cutoff() + light.get_cone_size();

    return {
        .id = light.get_object_id(),
        .active = light.is_active,
        .type = static_cast<RenderLightType>(static_cast<std::uint8_t>(light.get_type())),
        .position = light.transform.get_global_position(),
        .direction = light.get_direction(),
        .ambient = light.get_ambient(),
        .diffuse = light.get_diffuse(),
        .specular = light.get_specular(),
        .inner_cutoff_cos = glm::cos(glm::radians(inner_angle)),
        .outer_cutoff_cos = glm::cos(glm::radians(outer_angle)),
        .outer_angle_degrees = light.get_cone_angle_outer_cutoff(),
        .cone_size_degrees = light.get_cone_size(),
        .attenuation_radius = light.get_attenuation_radius(),
        .effective_radius = light.get_effective_radius(),
        .intensity = light.get_intensity(),
        .casts_shadows = light.get_cast_shadows()
    };
}

vector<RenderLight> RendererAdapter::make_render_lights(const vector<Light*>& lights)
{
    vector<RenderLight> render_lights;
    render_lights.reserve(lights.size());

    for (const Light* light : lights)
    {
        if (light)
        {
            render_lights.push_back(make_render_light(*light));
        }
    }

    return render_lights;
}
