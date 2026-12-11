#pragma once

#include <glad/glad.h>

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

static constexpr GLuint CAMERA_UBO_BINDING = 0;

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

    std::uint32_t viewport_width = 1;
    std::uint32_t viewport_height = 1;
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
