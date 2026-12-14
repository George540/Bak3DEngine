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
#include <memory>
#include <span>
#include <unordered_map>

#include "renderer_descriptors.h"
#include "Buffers/data_buffer.h"
#include "Buffers/frame_buffer.h"

const std::vector<const char*> resolution_labels = { "512", "1024", "2048", "4096" };
constexpr GLuint resolution_values[] = { 512, 1024, 2048, 4096 };
constexpr GLuint SHADOW_DATA_SSBO_BINDING = 14;
constexpr GLuint SHADOW_MAP_TEXTURE_UNIT = 8; // must match layout(binding = 8) in Common_Global.glsl
constexpr GLuint POINT_SHADOW_MAP_TEXTURE_UNIT = 9; // must match Common_Global.glsl
constexpr int MAX_SHADOW_CASCADES = 3; // near, mid, far

struct ShadowGPUData
{
    glm::mat4 light_space_matrix[MAX_SHADOW_CASCADES] = { glm::mat4(1.0f), glm::mat4(1.0f), glm::mat4(1.0f) };
    glm::vec4 bias_params = glm::vec4(0.0f);       // x = const bias, y = slope bias, z = normal offset (texels), w = PCF radius
    glm::vec4 projection_params = glm::vec4(0.0f); // x = near, y = far (cascade 0), z = scale (cascade 0), w = 1 perspective / 0 ortho / 2 point
    glm::vec4 map_params = glm::vec4(0.0f);        // x = resolution, y = cascade count, z = light size, w = max filter radius
    glm::vec4 pcss_params = glm::vec4(0.0f);       // x = blocker samples, y = filter samples, z = flags, w = first layer (planar) | cube layer (point)
    glm::vec4 cascade_splits = glm::vec4(1e30f);   // xyz = view-space far depth per cascade
    glm::vec4 cascade_scales = glm::vec4(0.0f);    // xyz = frustum scale per cascade
    glm::vec4 cascade_far = glm::vec4(0.0f);       // xyz = far plane per cascade
};
static constexpr GLsizei SHADOW_GPU_DATA_SIZE = sizeof(ShadowGPUData);
static_assert(SHADOW_GPU_DATA_SIZE == 304, "Must match ShadowData std430 layout");

// Tunable settings collected in a single payload
struct ShadowSettings
{
    bool cast_shadows = true;
    
    GLuint resolution = 2048;

    float depth_bias_texels = 1.0f;
    float slope_bias_texels = 2.0f;
    float normal_offset_texels = 1.5f;
    int pcf_radius = 1; // 1 = 3x3, 2 = 5x5 (PCSS never goes below this)
    bool cull_front_faces = false; // render back faces into the map (acne + peter panning); single-sided planes won't cast

    // Depth pass slope-scale bias
    float polygon_offset_factor = 1.5f;
    float polygon_offset_units = 2.0f;

    // PCSS
    bool pcss_enabled = true;
    bool receiver_plane_bias = true;
    float directional_angular_size_degrees = 0.53f; // full angular diameter (the sun is ~0.53)
    float spot_light_radius = 0.25f; // world units
    int blocker_samples = 16;
    int filter_samples = 32;
    float max_filter_radius_texels = 24.0f;

    float near_plane = 0.1f;

    GLuint initial_layers = 4; // Starting array capacity, which grows by doubling to keep reallocation rare
    GLuint max_casters = 0; // 0 = limited only by GL_MAX_ARRAY_TEXTURE_LAYERS (which is 2048)

    // Cascades
    int cascade_count = 3;
    float cascade_split_lambda = 0.75f; // 0 = uniform, 1 = logarithmic
    float cascade_max_distance = 100.0f; // beyond this, fragments are lit
    float cascade_caster_extension = 50.0f; // how far toward the light casters are still captured
    bool cascade_stabilize = true; // texel snapping

    // Spot (perspective)
    float spot_max_range = 100.0f;
    float spot_fov_margin_degrees = 2.0f;

    // Point
    GLuint point_resolution = 1024; // 1024^2 x 4B x 6 faces = 24 MB per light
    GLuint point_max_casters = 8;
    float point_max_range = 300.0f;

    bool operator==(const ShadowSettings&) const = default;
};

/*
 * Renders a single shadow map (first active light) and uploads matrices/params to the GPU.
 */
class ShadowRenderer
{
public:
    static void initialize();
    static void shutdown();
    static void render();

    static int get_shadow_index(uint32_t light_id);
    static GLuint get_shadow_map_texture() { return m_shadow_fbo ? m_shadow_fbo->get_depth_texture() : 0; }
    static GLuint get_light_preview_texture(uint32_t light_id, int cascade = 0);
    static int get_light_cascade_count(uint32_t light_id);
    static ShadowSettings& get_settings() { return m_settings; }
    static void set_settings(const ShadowSettings& s) { m_settings = s; }

    static void select_casters(std::span<const RenderLight> visible_lights, const RenderView& view);
    static void clear_casters();

    static bool is_modified() { return m_settings != ShadowSettings{}; }
    static void reset_settings();
    static void apply_resolution(GLuint resolution);

private:
    static ShadowGPUData build_shadow_data(const RenderLight& light, const RenderView& view, GLuint first_layer, int cube_layer);
    static void ensure_layer_capacity(size_t needed);
    static void ensure_cube_capacity(size_t needed);
    static void render_point_lights();
    static void update_and_upload_data();

    static std::unique_ptr<ShadowMapFrameBuffer> m_shadow_fbo;
    static std::unique_ptr<ShadowCubeMapFrameBuffer> m_point_shadow_fbo;
    static std::unique_ptr<ShaderStorageBuffer> m_shadow_ssbo;
    static std::vector<RenderLight> m_light_casters;
    static std::unordered_map<uint32_t, int> m_shadow_index_by_id;
    static std::vector<ShadowGPUData> m_shadow_data;
    static GLuint m_max_layers;
    static ShadowSettings m_settings;
    static GLuint m_max_cube_layers;
    static std::array<GLuint, MAX_SHADOW_CASCADES> m_preview_views;
};
