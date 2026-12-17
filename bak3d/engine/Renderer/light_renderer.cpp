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

#include "light_renderer.h"

#include "shadow_renderer.h"
#include "Common/logger.h"

using namespace std;

unique_ptr<ShaderStorageBuffer> LightRenderer::m_lights_ssbo;
vector<LightGPUData> LightRenderer::m_staging_lights;
vector<RenderLight> LightRenderer::m_visible_lights;
int LightRenderer::m_visible_light_count = 0;

namespace
{
    constexpr GLsizei INITIAL_LIGHT_CAPACITY = 256;
}

void LightRenderer::initialize()
{
    m_staging_lights.reserve(INITIAL_LIGHT_CAPACITY);
    m_lights_ssbo = make_unique<ShaderStorageBuffer>(0, nullptr, 15, GL_DYNAMIC_DRAW);

    B3D_LOG_INFO("LightManager initialized (SSBO capacity: %d lights).", INITIAL_LIGHT_CAPACITY);
}

void LightRenderer::shutdown()
{
    m_lights_ssbo.reset();
    m_staging_lights.clear();
}

void LightRenderer::update_and_upload_data(span<const RenderLight> render_lights, const RenderView& view, const bool allow_shadows)
{
    m_visible_light_count = 0;
    m_visible_lights.clear();
    m_staging_lights.clear();

    const RenderFrustum frustum = view.frustum();

    for (const RenderLight& light : render_lights)
    {
        if (!light.active)
        {
            continue;
        }

        // Directional lights affect the whole scene.
        // Other light types are culled using their attenuation sphere, matching the old behavior.
        if (light.type != RenderLightType::Directional)
        {
            const float radius = glm::max(light.effective_radius, 0.0f);
            if (!frustum.contains_sphere(light.position, radius))
            {
                continue;
            }
        }

        m_visible_lights.push_back(light);
    }

    // This must run even when the list is empty so previous frame casters
    // and shadow indices are cleared.
    if (allow_shadows)
    {
        ShadowRenderer::select_casters(m_visible_lights, view);
    }
    else
    {
        ShadowRenderer::clear_casters();
    }

    m_staging_lights.reserve(m_visible_lights.size());

    for (const RenderLight& light : m_visible_lights)
    {
        LightGPUData gpu{};
        gpu.position = glm::vec4(light.position, light.inner_cutoff_cos);
        gpu.direction = glm::vec4(light.direction, light.outer_cutoff_cos);
        gpu.ambient = glm::vec4(light.ambient, light.attenuation_radius);
        gpu.diffuse = glm::vec4(light.diffuse, light.intensity);
        gpu.specular = glm::vec4(light.specular, 0.0f);
        gpu.type = static_cast<int32_t>(light.type);
        gpu.shadow_index = allow_shadows ? ShadowRenderer::get_shadow_index(light.id) : -1;

        m_staging_lights.push_back(gpu);
    }

    m_visible_light_count = static_cast<int>(m_staging_lights.size());
    if (m_visible_light_count == 0)
    {
        return;
    }

    const auto required_size = static_cast<GLsizeiptr>(m_staging_lights.size()) * LIGHT_GPU_DATA_SIZE;

    m_lights_ssbo->bind();
    m_lights_ssbo->bind_buffer_data(m_staging_lights.data(), required_size);
    m_lights_ssbo->bind_to_binding_point(LIGHTS_SSBO_BINDING);
}
