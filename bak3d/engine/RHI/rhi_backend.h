#pragma once

#include <string>

struct GLFWwindow;

enum class RHIBackendType
{
    OpenGL,
    D3D12,
    D3D11,
    Vulkan,
    Metal4
};

struct RHICapabilities
{
    std::string device_name;
    int api_major = 0;
    int api_minor = 0;
    int max_compute_work_group_count[3] = {};
    int max_compute_work_group_size[3] = {};
    int max_compute_work_group_invocations = 0;
    int max_geometry_output_vertices = 0;
    int max_geometry_output_components = 0;
    int max_geometry_shader_invocations = 0;
};

/**
 * The Render Hardware Interface module. An abstraction layer that handles all Graphics API at once.
 */
class RHIBackend
{
public:
    virtual ~RHIBackend() = default;
    RHIBackend(const RHIBackend&) = delete;
    RHIBackend& operator=(const RHIBackend&) = delete;

    virtual RHIBackendType get_type() const = 0;
    virtual bool initialize(GLFWwindow* window) = 0;
    virtual void shutdown() = 0;
    virtual const RHICapabilities& get_capabilities() const = 0;

protected:
    RHIBackend() = default;
};
