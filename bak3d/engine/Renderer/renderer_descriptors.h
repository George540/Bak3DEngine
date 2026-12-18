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

constexpr static float POST_PROCESS_COLORING_SLIDER_CLAMP = 10.0f;

constexpr static int PREVIEW_THUMBNAIL_SIZE = 256;

static constexpr GLuint WORK_GROUP_LOCAL_SIZE = 64;

static constexpr GLint SWIZZLE_MASK[] = { GL_RED, GL_RED, GL_RED, GL_ONE };

static constexpr GLsizei FLOAT_SIZE = sizeof(float);
static constexpr GLsizei VEC2_SIZE = sizeof(glm::vec2);
static constexpr GLsizei VEC3_SIZE = sizeof(glm::vec3);
static constexpr GLsizei VEC4_SIZE = sizeof(glm::vec4);
static constexpr GLsizei UVEC4_SIZE = sizeof(glm::uvec4);
static constexpr GLsizei UINT_SIZE = sizeof(GLuint);
static constexpr GLsizei INT_SIZE = sizeof(GLint);
static constexpr GLsizei MAT4_SIZE = sizeof(glm::mat4);

/*
 * Uniform Data struct for debug views and other page-related data.
 * Note: These are NOT post-processing data.
 */
struct PagesData
{
    glm::vec4 depth_settings = glm::vec4(0.1f, 1.0f, 0.0f, 0.0f);
    int debug_mode = 2;
    int show_cascades = 1;
    float _padding[3]; 
};
static constexpr GLsizei PAGES_DATA_SIZE = sizeof(PagesData);
// @TODO: Make a sizeof constexpr for every custom struct that is used as a size

enum class DebugViewMode : int32_t
{
    Lit = 0,
    GBuffer_Position,
    GBuffer_Albedo,
    GBuffer_Normals,
    GBuffer_Specular,
    Depth,
    ShadowMask,
    AO,
    Count
};

inline const char* to_string(const DebugViewMode debug_view_enum)
{
    switch (debug_view_enum)
    {
        case DebugViewMode::Lit: return "Lit";
        case DebugViewMode::GBuffer_Position: return "GBuffer P";
        case DebugViewMode::GBuffer_Albedo: return "GBuffer A";
        case DebugViewMode::GBuffer_Normals: return "GBuffer N";
        case DebugViewMode::GBuffer_Specular: return "GBuffer S";
        case DebugViewMode::Depth: return "Depth";
        case DebugViewMode::ShadowMask: return "Shadows";
        case DebugViewMode::AO: return "AO";
        case DebugViewMode::Count: return "Count";
        default: return "unknown";
    }
}

enum class OverlaysFlags : uint32_t
{
    None = 0,
    WorldGrid = 1 << 0,
    LightIcons = 1 << 1,
    LightGeometry = 1 << 2,
    ObjectPreview = 1 << 3,
    CameraGeometry = 1 << 5,
    CameraIcons = 1 << 6,
    // @TODO: Add camera icons flag
    All = WorldGrid | LightIcons | LightGeometry | ObjectPreview | CameraGeometry | CameraIcons
};

// Bitwise AND operator
inline bool operator&(OverlaysFlags a, OverlaysFlags b)
{
    return (static_cast<int32_t>(a) & static_cast<int32_t>(b)) != 0;
}

// Bitwise XOR compound assignment operator
inline OverlaysFlags& operator^=(OverlaysFlags& a, OverlaysFlags b)
{
    a = static_cast<OverlaysFlags>(static_cast<int32_t>(a) ^ static_cast<int32_t>(b));
    return a;
}

// Bitwise OR operator
inline OverlaysFlags operator|(OverlaysFlags a, OverlaysFlags b)
{
    return static_cast<OverlaysFlags>(static_cast<int32_t>(a) | static_cast<int32_t>(b));
}


struct OverlayFlagsDefinition
{
    OverlaysFlags flag;
    const char* label;
    const char* description;
};

enum class SkyboxMode : int
{
    Cubemap,
    Equirectangular,
    HDRI,
    LUT,
    AtmosphericScattering,
    Count
};

struct SkyboxModeInfo
{
    SkyboxMode mode;
    const char* label;
    const char* material_name;
    bool implemented;
};

inline constexpr std::array SkyboxModeInfos =
{
    SkyboxModeInfo { .mode = SkyboxMode::Cubemap,               .label = "Cubemap",                .material_name = "skybox", .implemented = true },
    SkyboxModeInfo { .mode = SkyboxMode::Equirectangular,       .label = "Equirectangular (WIP)",  .material_name = "",        .implemented = false },
    SkyboxModeInfo { .mode = SkyboxMode::HDRI,                  .label = "HDRI (WIP)",             .material_name = "",        .implemented = false },
    SkyboxModeInfo { .mode = SkyboxMode::LUT,                   .label = "LUT (WIP)",              .material_name = "",        .implemented = false },
    SkyboxModeInfo { .mode = SkyboxMode::AtmosphericScattering, .label = "Atmospheric Scattering (WIP)", .material_name = "", .implemented = false },
};
static_assert(SkyboxModeInfos.size() == static_cast<size_t>(SkyboxMode::Count), "SkyboxModeInfos must match SkyboxMode");

// Unique cube vertices (8 total)
static const std::vector<glm::vec3> CUBE_VERTICES_SOLID =
{
    {-0.5f, -0.5f, -0.5f}, // 0
    { 0.5f, -0.5f, -0.5f}, // 1
    { 0.5f,  0.5f, -0.5f}, // 2
    {-0.5f,  0.5f, -0.5f}, // 3
    {-0.5f, -0.5f,  0.5f}, // 4
    { 0.5f, -0.5f,  0.5f}, // 5
    { 0.5f,  0.5f,  0.5f}, // 6
    {-0.5f,  0.5f,  0.5f}  // 7
};

// Indices for the Element Buffer Object (EBO) - 12 triangles (36 indices)
static const std::vector<GLuint> CUBE_INDICES_SOLID =
{
    0, 1, 2, 2, 3, 0,  // Front face
    1, 5, 6, 6, 2, 1,  // Right face
    5, 4, 7, 7, 6, 5,  // Back face
    4, 0, 3, 3, 7, 4,  // Left face
    3, 2, 6, 6, 7, 3,  // Top face
    4, 5, 1, 1, 0, 4   // Bottom face
};

// Vector of glm::vec3 for cube vertices
static const std::vector<glm::vec3> CUBE_VERTICES_EDGED =
{
    {-0.5f, -0.5f, -0.5f},  // 0
    { 0.5f, -0.5f, -0.5f},  // 1
    { 0.5f,  0.5f, -0.5f},  // 2
    {-0.5f,  0.5f, -0.5f},  // 3
    {-0.5f, -0.5f,  0.5f},  // 4
    { 0.5f, -0.5f,  0.5f},  // 5
    { 0.5f,  0.5f,  0.5f},  // 6
    {-0.5f,  0.5f,  0.5f}   // 7
};

// Vector of GLuint for cube indices (edges)
static const std::vector<GLuint> CUBE_INDICES_EDGED =
{
    0, 1,  1, 2,  2, 3,  3, 0,  // Bottom face edges
    4, 5,  5, 6,  6, 7,  7, 4,  // Top face edges
    0, 4,  1, 5,  2, 6,  3, 7   // Vertical edges
};

static const std::vector<glm::vec3> CUBE_VERTICES_WIREFRAME =
{
    {-0.5f, -0.5f, -0.5f},  // 0 bottom-left-back
    { 0.5f, -0.5f, -0.5f},  // 1 bottom-right-back
    { 0.5f,  0.5f, -0.5f},  // 2 top-right-back
    {-0.5f,  0.5f, -0.5f},  // 3 top-left-back
    {-0.5f, -0.5f,  0.5f},  // 4 bottom-left-front
    { 0.5f, -0.5f,  0.5f},  // 5 bottom-right-front
    { 0.5f,  0.5f,  0.5f},  // 6 top-right-front
    {-0.5f,  0.5f,  0.5f},  // 7 top-left-front
};

static const std::vector<GLuint> CUBE_INDICES_WIREFRAME =
{
    0, 1,  1, 2,  2, 3,  3, 0,  // back face
    4, 5,  5, 6,  6, 7,  7, 4,  // front face
    0, 4,  1, 5,  2, 6,  3, 7   // connecting edges
};

// Unique vertices for the line (locally centered at origin, pointing down)
static const std::vector<glm::vec3> LINE_VERTICES =
{
    {0.0f, 0.0f, 0.0f}, // 0: Start point
    {0.0f, 0.0f, -1.0f} // 1: End point
};

static const std::vector<GLuint> LINE_INDICES =
{
    0, 1  // Single line connecting two points
};

struct AxisVertex
{
    glm::vec3 position;
    glm::vec3 color;
};

static const std::vector<AxisVertex> AXIS_VERTICES =
{
    {{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}, // X red line
    {{1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},

    {{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}, // Y green line
    {{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},

    {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}, // Z blue line
    {{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}
};

static const std::vector<GLuint> AXIS_INDICES =
{
    0, 1,  // X-axis (Red)
    2, 3,  // Y-axis (Green)
    4, 5   // Z-axis (Blue)
};

// Quad vertex data: vec4(position.xy, texCoord.xy)
static const std::vector<glm::vec4> QUAD_VERTICES =
{
    {0.0f, 0.0f, 0.0f, 0.0f},  // Bottom-left  (pos: 0,0, tex: 0,0)
    {1.0f, 0.0f, 1.0f, 0.0f},  // Bottom-right (pos: 1,0, tex: 1,0)
    {1.0f, 1.0f, 1.0f, 1.0f},  // Top-right    (pos: 1,1, tex: 1,1)
    {0.0f, 1.0f, 0.0f, 1.0f}   // Top-left     (pos: 0,1, tex: 0,1)
};

// Quad element indices (EBO)
static const std::vector<GLuint> QUAD_INDICES =
{
    0, 1, 2,  // First triangle (bottom-left, bottom-right, top-right)
    2, 3, 0   // Second triangle (top-right, top-left, bottom-left)
};

struct InstanceGPUData
{
    glm::vec3 position;       // 12 bytes (x, y, z)
    float     scale;          //  4 bytes (uniform scale)
    glm::vec2 rotation_half;  //  4 bytes (packed Quaternion)
    uint32_t  color_packed;   //  4 bytes (RGBA8 packed into a single uint)
};
static constexpr GLsizei INSTANCE_GPU_DATA_SIZE = sizeof(InstanceGPUData);
static_assert(sizeof(InstanceGPUData) == 28, "InstanceGPUData must stay tightly packed for GPU upload");
// Total: 24 to 28 bytes depending on alignment/packing technique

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
