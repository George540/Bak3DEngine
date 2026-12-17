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

#include "shadow_renderer.h"

#include <algorithm>

#include "bounding_volume.h"
#include "debug_scope.h"

#include "renderer_resources.h"
#include "Resources/mesh_data.h"
#include "Resources/shader.h"

#include "Scene/scene_manager.h"

using namespace std;

unique_ptr<ShadowMapFrameBuffer> ShadowRenderer::m_shadow_fbo;
unique_ptr<ShadowCubeMapFrameBuffer> ShadowRenderer::m_point_shadow_fbo;
unique_ptr<ShaderStorageBuffer> ShadowRenderer::m_shadow_ssbo;
vector<RenderLight> ShadowRenderer::m_light_casters;
unordered_map<uint32_t, int> ShadowRenderer::m_shadow_index_by_id;
vector<ShadowGPUData> ShadowRenderer::m_shadow_data;
GLuint ShadowRenderer::m_max_layers = 1;
ShadowSettings ShadowRenderer::m_settings;
GLuint ShadowRenderer::m_max_cube_layers = 1;
array<GLuint, MAX_SHADOW_CASCADES> ShadowRenderer::m_preview_views = {};

namespace
{
    array<glm::vec3, 8> build_slice_corners(const RenderView& view, const float slice_near, const float slice_far)
    {
        const glm::mat4 inverse_view_point = glm::inverse(glm::perspective(glm::radians(view.fov_degrees), static_cast<float>(view.viewport_width) / static_cast<float>(view.viewport_height), slice_near, slice_far) * view.view);
        array<glm::vec3, 8> corners;
        int index = 0;
        // Get sliced corners of camera frustum in world coordinates
        for (const float x : { -1.0f, 1.0f })
        {
            for (const float y : { -1.0f, 1.0f })
            {
                for (const float z : { -1.0f, 1.0f })
                {
                    const glm::vec4 point = inverse_view_point * glm::vec4(x, y, z, 1.0f);
                    corners[index++] = glm::vec3(point) / point.w;
                }
            }
        }
        return corners;
    }

    array<float, MAX_SHADOW_CASCADES> build_cascade_splits(const float near_plane, const float far_plane, const int count, const float lambda)
    {
        array<float, MAX_SHADOW_CASCADES> splits{};
        for (int i = 0; i < MAX_SHADOW_CASCADES; ++i)
        {
            const float point = static_cast<float>(glm::min(i + 1, count)) / static_cast<float>(count);
            const float logarithmic = near_plane * glm::pow(far_plane / near_plane, point);
            const float linear = near_plane + (far_plane - near_plane) * point;
            splits[i] = glm::mix(linear, logarithmic, lambda);
        }
        return splits;
    }
    
    array<glm::mat4, 6> build_point_face_matrices(const glm::vec3& p, const float near_plane, const float far_plane)
    {
        const glm::mat4 proj = glm::perspective(glm::half_pi<float>(), 1.0f, near_plane, far_plane);
        // Standard GL cubemap face orientations: +X -X +Y -Y +Z -Z
        constexpr glm::vec3 directions[6] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
        constexpr glm::vec3 up_vectors[6] = { {0,-1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}, {0,-1,0}, {0,-1,0} };
        array<glm::mat4, 6> m;
        for (int i = 0; i < 6; ++i)
        {
            m[i] = proj * glm::lookAt(p, p + directions[i], up_vectors[i]);
        }
        return m;
    }
}

void ShadowRenderer::initialize()
{
    GLint hardware_layers = 1;
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &hardware_layers);
    m_max_layers = static_cast<GLuint>(hardware_layers);
    m_max_cube_layers = glm::max(1u, glm::min(static_cast<GLuint>(hardware_layers) / 6, m_settings.point_max_casters));
    if (m_settings.max_casters > 0)
    {
        m_max_layers = glm::min(m_max_layers, m_settings.max_casters);
    }

    const GLuint layers = glm::clamp(m_settings.initial_layers, 1u, m_max_layers);
    m_shadow_fbo = make_unique<ShadowMapFrameBuffer>(m_settings.resolution, layers, "ShadowMap");
    m_shadow_ssbo = make_unique<ShaderStorageBuffer>(0, nullptr, SHADOW_DATA_SSBO_BINDING, GL_DYNAMIC_DRAW);
    m_point_shadow_fbo = make_unique<ShadowCubeMapFrameBuffer>(m_settings.point_resolution, glm::min(2u, m_max_cube_layers), "PointShadowMap");
}

void ShadowRenderer::shutdown()
{
    for (GLuint& view : m_preview_views)
    {
        if (view != 0)
        {
            glDeleteTextures(1, &view);
            view = 0;
        }
    }

    m_light_casters.clear();
    m_shadow_index_by_id.clear();
    m_shadow_data.clear();
    m_shadow_fbo.reset();
    m_shadow_ssbo.reset();
    m_point_shadow_fbo.reset();
}

void ShadowRenderer::render()
{
    update_and_upload_data();

    if (m_light_casters.empty())
    {
        return;
    }

    const ShaderRef shader = RenderResources::get_shader("shadow_depth");

    // Planar mapping
    glActiveTexture(GL_TEXTURE0 + SHADOW_MAP_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    glActiveTexture(GL_TEXTURE0);

    // Omni mapping
    glActiveTexture(GL_TEXTURE0 + POINT_SHADOW_MAP_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, 0);
    glActiveTexture(GL_TEXTURE0);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(m_settings.cull_front_faces ? GL_FRONT : GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(m_settings.polygon_offset_factor, m_settings.polygon_offset_units);

    shader->use();
    for (size_t i = 0; i < m_light_casters.size(); ++i)
    {
        if (m_light_casters[i].type == RenderLightType::Point)
        {
            continue;
        }

        const ShadowGPUData& data = m_shadow_data[i];
        const int cascade_count = static_cast<int>(data.map_params.y);
        const auto first_layer = static_cast<GLuint>(data.pcss_params.w);

        for (int cascade = 0; cascade < cascade_count; ++cascade)
        {
            DebugScopeGroup scope("Shadow Cascade");

            m_shadow_fbo->bind_layer(first_layer + cascade);
            glClear(GL_DEPTH_BUFFER_BIT);

            const glm::mat4& light_space = data.light_space_matrix[cascade];
            shader->set_mat4("light_space_matrix", light_space);
            const Frustum light_frustum(light_space);

            for (const Mesh* mesh : SceneManager::get_current_scene()->get_all_meshes())
            {
                if (!mesh->is_visible() || !mesh->has_mesh())
                {
                    continue;
                }
                
                const auto* mesh_data = dynamic_cast<const MeshData*>(mesh->get_mesh().operator->());
                if (!mesh_data)
                {
                    continue;
                }

                const glm::mat4 model = mesh->transform.get_global_model_matrix();
                if (!mesh_data->get_aabb().is_on_frustum(light_frustum, model))
                {
                    continue;
                }

                shader->set_mat4("model", model);
                mesh_data->draw();
            }
        }
    }
    shader->unuse();

    // Early exit if no point light casters
    if (ranges::any_of(m_light_casters, [](const RenderLight& l) { return l.type == RenderLightType::Point; }))
    {
        render_point_lights();
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
    glCullFace(GL_BACK);
    m_shadow_fbo->unbind();

    // Leave the array bound for the forward and deferred passes
    glActiveTexture(GL_TEXTURE0 + SHADOW_MAP_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_2D_ARRAY, m_shadow_fbo->get_depth_texture());
    glActiveTexture(GL_TEXTURE0);

    glActiveTexture(GL_TEXTURE0 + POINT_SHADOW_MAP_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, m_point_shadow_fbo->get_depth_texture());
    glActiveTexture(GL_TEXTURE0);
}

int ShadowRenderer::get_shadow_index(const uint32_t light_id)
{
    const auto it = m_shadow_index_by_id.find(light_id);
    return it == m_shadow_index_by_id.end() ? -1 : it->second;
}

int ShadowRenderer::get_light_cascade_count(const uint32_t light_id)
{
    const int shadow_index = get_shadow_index(light_id);
    if (shadow_index < 0)
    {
        return 0;
    }

    const auto index = static_cast<size_t>(shadow_index);
    if (index >= m_light_casters.size() || index >= m_shadow_data.size())
    {
        return 0;
    }

    if (m_light_casters[index].type == RenderLightType::Point)
    {
        return 0; // Point lights use cubemap shadows, not cascades
    }

    return static_cast<int>(m_shadow_data[index].map_params.y);
}

GLuint ShadowRenderer::get_light_preview_texture(const uint32_t light_id, const int cascade)
{
    const GLuint source = get_shadow_map_texture();
    if (source == 0 || cascade < 0 || cascade >= get_light_cascade_count(light_id))
    {
        return 0;
    }

    const auto layer = static_cast<GLuint>(m_shadow_data[get_shadow_index(light_id)].pcss_params.w) + cascade;

    GLuint& view = m_preview_views[cascade];
    if (view != 0)
    {
        glDeleteTextures(1, &view);
    }
    glGenTextures(1, &view);
    glTextureView(view, GL_TEXTURE_2D, source, GL_DEPTH_COMPONENT32F, 0, 1, layer, 1);

    glBindTexture(GL_TEXTURE_2D, view);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, SWIZZLE_MASK);
    glBindTexture(GL_TEXTURE_2D, 0);

    return view;
}

void ShadowRenderer::select_casters(span<const RenderLight> visible_lights, const RenderView& view)
{
    struct Candidate
    {
        size_t light_index;
        float score;
    };

    m_light_casters.clear();
    m_shadow_index_by_id.clear();
    m_shadow_data.clear();

    if (!m_settings.cast_shadows)
    {
        return;
    }

    const ShaderRef shader = RenderResources::get_shader("shadow_depth");
    if (!shader || !shader->is_shader_compiled())
    {
        return;
    }

    vector<Candidate> planar;
    vector<Candidate> omni;
    planar.reserve(visible_lights.size());
    omni.reserve(visible_lights.size());

    for (size_t i = 0; i < visible_lights.size(); ++i)
    {
        const RenderLight& light = visible_lights[i];
        if (!light.casts_shadows)
        {
            continue;
        }

        const float distance = glm::distance(view.position, light.position);
        const float score = light.intensity * light.effective_radius / (1.0f + distance);

        switch (light.type)
        {
        case RenderLightType::Directional:
            planar.push_back({.light_index = i, .score = FLT_MAX});
            break;

        case RenderLightType::Spot:
            planar.push_back({.light_index = i, .score = score});
            break;

        case RenderLightType::Point:
            omni.push_back({.light_index = i, .score = score});
            break;

        default:
            break;
        }
    }

    const int cascade_count = glm::clamp(m_settings.cascade_count, 1, MAX_SHADOW_CASCADES);

    const auto trim = [](vector<Candidate>& list, const size_t limit)
    {
        if (list.size() <= limit)
        {
            return;
        }

        const auto middle = list.begin() + static_cast<vector<Candidate>::difference_type>(limit);

        ranges::partial_sort(
            list.begin(),
            middle,
            list.end(),
            [](const Candidate& a, const Candidate& b)
            {
                return a.score > b.score;
            });

        list.resize(limit);
    };

    trim(planar, m_max_layers / MAX_SHADOW_CASCADES);
    trim(omni, m_max_cube_layers);

    ensure_layer_capacity(planar.size() * cascade_count);
    ensure_cube_capacity(omni.size());

    GLuint next_layer = 0;

    for (const Candidate& candidate : planar)
    {
        const RenderLight& light = visible_lights[candidate.light_index];
        const int shadow_index = static_cast<int>(m_shadow_data.size());

        m_light_casters.push_back(light);
        m_shadow_index_by_id.emplace(light.id, shadow_index);
        m_shadow_data.push_back(build_shadow_data(light, view, next_layer, 0));

        next_layer += cascade_count;
    }

    int cube_layer = 0;

    for (const Candidate& candidate : omni)
    {
        const RenderLight& light = visible_lights[candidate.light_index];
        const int shadow_index = static_cast<int>(m_shadow_data.size());

        m_light_casters.push_back(light);
        m_shadow_index_by_id.emplace(light.id, shadow_index);
        m_shadow_data.push_back(build_shadow_data(light, view, 0, cube_layer++));
    }
}

void ShadowRenderer::clear_casters()
{
    m_light_casters.clear();
    m_shadow_data.clear();
    m_shadow_index_by_id.clear();
}

void ShadowRenderer::reset_settings()
{
    constexpr ShadowSettings defaults{};
    m_settings = defaults;
    apply_resolution(defaults.resolution);
}

void ShadowRenderer::apply_resolution(GLuint resolution)
{
    m_settings.resolution = resolution;
    if (resolution == m_shadow_fbo->get_width())
    {
        return;
    }
    // Keep the layer count so no caster is lost
    m_shadow_fbo = make_unique<ShadowMapFrameBuffer>(resolution, m_shadow_fbo->get_layer_count(), "ShadowMap");
}

ShadowGPUData ShadowRenderer::build_shadow_data(const RenderLight& light, const RenderView& view, GLuint first_layer, int cube_layer)
{
    const ShadowSettings& settings = m_settings;

    ShadowGPUData data;
    data.bias_params = glm::vec4(settings.depth_bias_texels, settings.slope_bias_texels, settings.normal_offset_texels, static_cast<float>(settings.pcf_radius));

    // Cube map is already angularly uniform for point lights
    if (light.type == RenderLightType::Point)
    {
        const float far_plane = glm::min(light.effective_radius, settings.point_max_range);
        data.projection_params = glm::vec4(settings.near_plane, far_plane, 1.0f, 2.0f);
        data.map_params = glm::vec4(static_cast<float>(settings.point_resolution), 1.0f, 0.0f, 0.0f);
        data.pcss_params = glm::vec4(0.0f, static_cast<float>(glm::clamp(settings.filter_samples, 1, 32)), 0.0f, static_cast<float>(cube_layer));
        return data;
    }

    const bool is_directional = light.type == RenderLightType::Directional;
    const int cascade_count = glm::clamp(settings.cascade_count, 1, MAX_SHADOW_CASCADES);
    const float resolution = static_cast<float>(settings.resolution);

    const glm::vec3 direction = glm::normalize(light.direction);
    const glm::vec3 up = glm::abs(direction.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

    // Camera depth splits
    const float camera_near = view.near_plane;
    const float shadow_far = glm::max(glm::min(view.far_plane, settings.cascade_max_distance), camera_near + 0.1f);
    auto splits = build_cascade_splits(camera_near, shadow_far, cascade_count, settings.cascade_split_lambda);

    float light_size;
    float is_perspective;

    if (is_directional)
    {
        is_perspective = 0.0f;
        light_size = glm::tan(glm::radians(settings.directional_angular_size_degrees * 0.5f));

        const float extension = settings.cascade_caster_extension;
        for (int i = 0; i < cascade_count; ++i)
        {
            const auto corners = build_slice_corners(view, i == 0 ? camera_near : splits[i - 1], splits[i]);

            // Bounding sphere: rotation-invariant, so no shimmering on camera rotation
            glm::vec3 center(0.0f);
            for (const glm::vec3& corner : corners) center += corner;
            center /= 8.0f;
            float radius = 0.0f;
            for (const glm::vec3& corner : corners) radius = glm::max(radius, glm::distance(corner, center));
            radius = glm::ceil(radius * 16.0f) / 16.0f;

            const glm::vec3 eye = center - direction * (radius + extension);
            const glm::mat4 light_view = glm::lookAt(eye, center, up);
            const float far_plane = extension + 2.0f * radius;
            glm::mat4 projection = glm::ortho(-radius, radius, -radius, radius, settings.near_plane, far_plane);

            if (settings.cascade_stabilize) // snap world origin to the texel grid
            {
                const glm::vec4 origin = projection * light_view * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
                const float half_resolution = resolution * 0.5f;
                const glm::vec2 texel_position = glm::vec2(origin) * half_resolution;
                const glm::vec2 offset = (glm::round(texel_position) - texel_position) / half_resolution;
                projection[3][0] += offset.x;
                projection[3][1] += offset.y;
            }

            data.light_space_matrix[i] = projection * light_view;
            data.cascade_scales[i] = radius;
            data.cascade_far[i] = far_plane;
        }
    }
    else // Spotlight for now
    {
        // Cropped per cascade to the camera slice
        is_perspective = 1.0f;
        light_size = settings.spot_light_radius;

        const float half_angle = light.outer_angle_degrees + light.cone_size_degrees + settings.spot_fov_margin_degrees;
        const float fov = glm::radians(glm::min(half_angle * 2.0f, 170.0f));
        const float far_plane = glm::min(light.effective_radius, settings.spot_max_range);
        const float frustum_scale = glm::tan(fov * 0.5f);
        const glm::vec3 eye = light.position;
        const glm::mat4 base = glm::perspective(fov, 1.0f, settings.near_plane, far_plane) * glm::lookAt(eye, eye + direction, up);

        for (int i = 0; i < cascade_count; ++i)
        {
            float half_extent = 1.0f;
            glm::vec2 crop_center(0.0f);

            if (cascade_count > 1)
            {
                const auto corners = build_slice_corners(view, i == 0 ? camera_near : splits[i - 1], splits[i]);
                glm::vec2 min_ndc(FLT_MAX), max_ndc(-FLT_MAX);
                bool valid = true;
                for (const glm::vec3& corner : corners)
                {
                    const glm::vec4 clip = base * glm::vec4(corner, 1.0f);
                    if (clip.w <= 1e-4f)
                    {
                        valid = false; break;
                    }
                    const glm::vec2 ndc = glm::vec2(clip) / clip.w;
                    min_ndc = glm::min(min_ndc, ndc);
                    max_ndc = glm::max(max_ndc, ndc);
                }
                if (valid)
                {
                    min_ndc = glm::clamp(min_ndc, glm::vec2(-1.0f), glm::vec2(1.0f));
                    max_ndc = glm::clamp(max_ndc, glm::vec2(-1.0f), glm::vec2(1.0f));
                    if (min_ndc.x < max_ndc.x && min_ndc.y < max_ndc.y)
                    {
                        crop_center = (min_ndc + max_ndc) * 0.5f;
                        half_extent = glm::clamp(glm::max(max_ndc.x - min_ndc.x, max_ndc.y - min_ndc.y) * 0.5f, 0.05f, 1.0f);
                    }
                }
            }

            glm::mat4 crop(1.0f);
            crop[0][0] = 1.0f / half_extent;
            crop[1][1] = 1.0f / half_extent;
            crop[3][0] = -crop_center.x / half_extent;
            crop[3][1] = -crop_center.y / half_extent;

            data.light_space_matrix[i] = crop * base;
            data.cascade_scales[i] = frustum_scale * half_extent;
            data.cascade_far[i] = far_plane;
        }

        if (cascade_count == 1)
        {
            splits.fill(1e30f); // a single spot map covers everything
        }
    }

    const int flags = (settings.pcss_enabled ? 1 : 0) | (settings.receiver_plane_bias ? 2 : 0);

    data.projection_params = glm::vec4(settings.near_plane, data.cascade_far[0], data.cascade_scales[0], is_perspective);
    data.map_params = glm::vec4(resolution, static_cast<float>(cascade_count), light_size, settings.max_filter_radius_texels);
    data.pcss_params = glm::vec4(
        static_cast<float>(glm::clamp(settings.blocker_samples, 1, 64)),
        static_cast<float>(glm::clamp(settings.filter_samples, 1, 128)),
        static_cast<float>(flags),
        static_cast<float>(first_layer));
    data.cascade_splits = glm::vec4(splits[0], splits[1], splits[2], 0.0f);
    return data;
}

void ShadowRenderer::ensure_layer_capacity(size_t needed)
{
    const GLuint current = m_shadow_fbo->get_layer_count();
    if (needed <= current)
    {
        return;
    }
    const GLuint next = glm::min(glm::max(static_cast<GLuint>(needed), current * 2), m_max_layers);
    m_shadow_fbo->resize_layers(next);
}

void ShadowRenderer::ensure_cube_capacity(size_t needed)
{
    const GLuint current = m_point_shadow_fbo->get_cube_count();
    if (needed <= current)
        return;
    m_point_shadow_fbo->resize_cubes(glm::min(glm::max(static_cast<GLuint>(needed), current * 2), m_max_cube_layers));
}

void ShadowRenderer::render_point_lights()
{
    const ShaderRef shader = RenderResources::get_shader("shadow_cube");
    if (!shader || !shader->is_shader_compiled())
    {
        return;
    }

    DebugScopeGroup scope("Point Shadow Cubes");

    m_point_shadow_fbo->bind();
    glClear(GL_DEPTH_BUFFER_BIT); // layered attachment: clears every face of every cube (1.0 = lit)

    shader->use();
    for (size_t i = 0; i < m_light_casters.size(); ++i)
    {
        const RenderLight& light = m_light_casters[i];
        if (light.type != RenderLightType::Point)
        {
            continue;
        }

        const ShadowGPUData& data = m_shadow_data[i];
        const glm::vec3 position = light.position;
        const float far_plane = data.projection_params.y;

        const auto faces = build_point_face_matrices(position, m_settings.near_plane, far_plane);
        shader->set_mat4_array("face_matrices", faces.data(), 6);
        shader->set_int("layer_base", static_cast<int>(data.pcss_params.w) * 6);
        shader->set_vec3("light_position", position);
        shader->set_float("far_plane", far_plane);

        for (const Mesh* mesh : SceneManager::get_current_scene()->get_all_meshes())
        {
            if (!mesh->is_visible() || !mesh->has_mesh())
            {
                continue;
            }
            const auto* mesh_data = dynamic_cast<const MeshData*>(mesh->get_mesh().operator->());
            if (!mesh_data)
            {
                continue;
            }

            // Sphere-vs-sphere cull against the light's range
            const glm::mat4 model = mesh->transform.get_global_model_matrix();
            const BoundingSphere& s = mesh_data->get_sphere();
            const float scale = glm::max(glm::length(glm::vec3(model[0])), glm::max(glm::length(glm::vec3(model[1])), glm::length(glm::vec3(model[2]))));
            if (glm::distance(glm::vec3(model * glm::vec4(s.get_center(), 1.0f)), position) > far_plane + s.get_radius() * scale) continue;

            shader->set_mat4("model", model);
            mesh_data->draw();
        }
    }
    shader->unuse();
    m_point_shadow_fbo->unbind();
}

void ShadowRenderer::update_and_upload_data()
{
    if (m_shadow_data.empty())
    {
        return;
    }

    const auto size = static_cast<GLsizeiptr>(m_shadow_data.size()) * SHADOW_GPU_DATA_SIZE;
    m_shadow_ssbo->bind();
    m_shadow_ssbo->bind_buffer_data(m_shadow_data.data(), size);
    m_shadow_ssbo->bind_to_binding_point(SHADOW_DATA_SSBO_BINDING);
}
