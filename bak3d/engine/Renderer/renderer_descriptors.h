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
#include <vector>
#include <glad/glad.h>

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/gtc/matrix_access.hpp>

static constexpr GLuint CAMERA_UBO_BINDING = 0;

/**
 * Frustum structure for the Renderer's view
 */
struct RenderFrustum
{
    std::array<glm::vec4, 6> planes{};

    RenderFrustum() = default;

    explicit RenderFrustum(const glm::mat4& vp)
    {
        const glm::vec4 r0 = glm::row(vp, 0);
        const glm::vec4 r1 = glm::row(vp, 1);
        const glm::vec4 r2 = glm::row(vp, 2);
        const glm::vec4 r3 = glm::row(vp, 3);

        planes = { { r3 + r0, r3 - r0, r3 + r1, r3 - r1, r3 + r2, r3 - r2  }};

        for (glm::vec4& plane : planes)
        {
            if (const float plane_length = glm::length(glm::vec3(plane)); plane_length > 0.0f)
            {
                plane /= plane_length;
            }
        }
    }

    static RenderFrustum from_view_projection(const glm::mat4& view_projection_matrix)
    {
        return RenderFrustum(view_projection_matrix);
    }

    bool contains_sphere(const glm::vec3& center, const float radius) const
    {
        for (const glm::vec4& plane : planes)
        {
            if (glm::dot(glm::vec3(plane), center) + plane.w < -radius)
            {
                return false;
            }
        }
        return true;
    }
};

/**
 * Renderer-facing snapshot of a camera and its target viewport
 */
struct RenderView
{
    glm::mat4 view {1.0f};
    glm::mat4 projection {1.0f};
    glm::vec3 position {0.0f};

    float near_plane = 0.1f;
    float far_plane = 100.0f;
    float fov_degrees = 30.0f;

    std::uint32_t viewport_width = 1;
    std::uint32_t viewport_height = 1;

    RenderFrustum frustum() const
    {
        return RenderFrustum::from_view_projection(projection * view);
    }
};

/**
 * GPU upload data for the camera
 */
struct alignas(16) CameraViewGPUData
{
    glm::mat4 projection {1.0f};
    glm::mat4 view {1.0f};
    glm::vec4 position {0.0f};
};
static constexpr GLsizei CAMERA_VIEW_GPU_DATA_SIZE = sizeof(CameraViewGPUData);
static_assert(CAMERA_VIEW_GPU_DATA_SIZE == sizeof(glm::mat4) * 2 + sizeof(glm::vec4));

/**
 * Light type enum on the Renderer side. Values must match the light type constants in Common_Global.glsl
 */
enum class RenderLightType : uint8_t
{
    Directional = 0,
    Point = 1,
    Spot = 2,
    Area = 3
};

/**
 * Scene to Renderer input data for light
 */
struct RenderLight
{
    std::uint32_t id = 0;

    bool active = true;

    RenderLightType type = RenderLightType::Point;

    glm::vec3 position {0.0f};
    glm::vec3 direction {0.0f, -1.0f, 0.0f};
    glm::vec3 ambient {0.0f};
    glm::vec3 diffuse {1.0f};
    glm::vec3 specular {0.0f};

    float inner_cutoff_cos = 1.0f;
    float outer_cutoff_cos = 1.0f;

    float outer_angle_degrees = 17.5f;
    float cone_size_degrees = 1.0f;

    float attenuation_radius = 32.0f;
    float effective_radius = 32.0f;
    float intensity = 1.0f;

    bool casts_shadows = true;
};

struct alignas(16) LightGPUData
{
    glm::vec4 position;  // xyz = position, w = inner cutoff
    glm::vec4 direction; // xyz = direction, w = outer cutoff
    glm::vec4 ambient;   // xyz = ambient, w = attenuation radius
    glm::vec4 diffuse;   // xyz = diffuse, w = intensity
    glm::vec4 specular;  // xyz = specular, w = PADDING

    std::int32_t type = 0; // 4 bytes
    std::int32_t shadow_index = -1; // 4 bytes
    float padding[2] {}; // 8 bytes PADDING
};
static constexpr GLsizei LIGHT_GPU_DATA_SIZE = sizeof(LightGPUData);
