#include "opengl_backend.h"

#include <glad.h>
#include <GLFW/glfw3.h>

#include "Common/logger.h"

namespace
{
#ifdef _DEBUG
constexpr bool IS_OPENGL_DEBUG_VERBOSE = false;
#endif

void initialize_debug_output()
{
#ifdef _DEBUG
    if (!IS_OPENGL_DEBUG_VERBOSE)
    {
        return;
    }

    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback([](GLenum, GLenum type, GLuint id, GLenum severity,
                              GLsizei, const GLchar* message, const void*)
    {
        if (severity == GL_DEBUG_SEVERITY_LOW || severity == GL_DEBUG_SEVERITY_MEDIUM)
        {
            B3D_LOG_WARNING("[GL WARNING] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
        }
        else if (severity == GL_DEBUG_SEVERITY_HIGH)
        {
            B3D_LOG_ERROR("[GL ERROR] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
        }
        else if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
        {
            B3D_LOG_INFO("[GL LOG] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
        }
    }, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
#endif
}
}

bool OpenGLBackend::initialize(GLFWwindow* window)
{
    if (!window)
    {
        B3D_LOG_ERROR("OpenGL backend requires a valid window with a current context.");
        return false;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        B3D_LOG_ERROR("Failed to initialize GLAD.");
        return false;
    }

    initialize_debug_output();
    glGetError(); // Clear any context-setup error before normal rendering.

    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    m_capabilities.device_name = renderer ? renderer : "Unknown OpenGL device";
    glGetIntegerv(GL_MAJOR_VERSION, &m_capabilities.api_major);
    glGetIntegerv(GL_MINOR_VERSION, &m_capabilities.api_minor);

    B3D_LOG_INFO("OpenGL backend: %s (%s)", m_capabilities.device_name.c_str(), version ? version : "unknown version");

    for (int index = 0; index < 3; ++index)
    {
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, index, &m_capabilities.max_compute_work_group_count[index]);
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, index, &m_capabilities.max_compute_work_group_size[index]);
    }
    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &m_capabilities.max_compute_work_group_invocations);
    glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_VERTICES, &m_capabilities.max_geometry_output_vertices);
    glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_COMPONENTS, &m_capabilities.max_geometry_output_components);
    glGetIntegerv(GL_MAX_GEOMETRY_SHADER_INVOCATIONS, &m_capabilities.max_geometry_shader_invocations);
    return true;
}

void OpenGLBackend::shutdown()
{
    m_capabilities = {};
}
