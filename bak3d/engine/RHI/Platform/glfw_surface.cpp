#include "glfw_surface.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "Platform/window.h"

namespace
{
    bool make_current(void* window)
    {
        auto* glfw_window = static_cast<GLFWwindow*>(window);
        if (!glfw_window)
        {
            return false;
        }
        glfwMakeContextCurrent(glfw_window);
        return glfwGetCurrentContext() == glfw_window;
    }

    void* get_proc_address(const char* name)
    {
        return reinterpret_cast<void*>(glfwGetProcAddress(name));
    }

    void swap_buffers(void* window)
    {
        glfwSwapBuffers(static_cast<GLFWwindow*>(window));
    }
    void set_swap_interval(int interval)
    {
        glfwSwapInterval(interval);
    }
}

RHISurfaceDescriptor make_rhi_glfw_surface(GLFWwindow* window, const std::uint32_t width, const std::uint32_t height)
{
    RHISurfaceDescriptor surface;
    surface.platform = RHISurfacePlatform::GLFW;
    surface.native_window = window;

    if (window && window == Window::get_glfw_window())
    {
        surface.native_platform_window = Window::get_native_window();
    }
    surface.width = width;
    surface.height = height;
    surface.gl_context = { .make_current = make_current, .get_proc_address = get_proc_address, .swap_buffers = swap_buffers, .set_swap_interval = set_swap_interval };

    return surface;
}

RHISurfaceDescriptor make_rhi_win32_surface(void* hwnd, const std::uint32_t width, const std::uint32_t height)
{
    RHISurfaceDescriptor surface;
    surface.platform = RHISurfacePlatform::Win32;
    surface.native_window = hwnd;
    surface.native_platform_window = hwnd;
    surface.width = width;
    surface.height = height;
    return surface;
}
