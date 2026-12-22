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

#include "window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

#include <stb_image/stb_image.h>

#include "Common/logger.h"

namespace
{
    GLFWwindow* window = nullptr;
    GLFWmonitor* monitor = nullptr;
    const GLFWvidmode* video_mode = nullptr;
    Window::ScrollCallback scroll_callback = nullptr;
    Window::FramebufferSizeCallback framebuffer_size_callback = nullptr;
    WindowGraphicsAPI graphics_api = WindowGraphicsAPI::OpenGL;
    bool glfw_initialized = false;

    int to_glfw_key(const WindowKey key)
    {
        switch (key)
        {
            case WindowKey::Escape: return GLFW_KEY_ESCAPE;
            case WindowKey::Delete: return GLFW_KEY_DELETE;
            case WindowKey::W: return GLFW_KEY_W;
            case WindowKey::A: return GLFW_KEY_A;
            case WindowKey::S: return GLFW_KEY_S;
            case WindowKey::D: return GLFW_KEY_D;
            case WindowKey::Q: return GLFW_KEY_Q;
            case WindowKey::E: return GLFW_KEY_E;
            case WindowKey::F11: return GLFW_KEY_F11;
            case WindowKey::F12: return GLFW_KEY_F12;
        }
        return GLFW_KEY_UNKNOWN;
    }
}

bool Window::initialize(const WindowDescriptor& window_descriptor)
{
    if (window || glfw_initialized)
    {
        return false;
    }

    if (!glfwInit())
    {
        B3D_LOG_ERROR("Failed to initialize GLFW.");
        return false;
    }

    glfw_initialized = true;
    graphics_api = window_descriptor.graphics_api;

    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_MAXIMIZED, window_descriptor.maximized ? GLFW_TRUE : GLFW_FALSE);

    if (graphics_api == WindowGraphicsAPI::OpenGL)
    {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
#ifdef PLATFORM_OSX
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#else
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
#endif
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_DEPTH_BITS, 24);
    }
    else
    {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    }

    monitor = glfwGetPrimaryMonitor();
    video_mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    const int width = window_descriptor.width > 0 ? window_descriptor.width : (video_mode ? video_mode->width : 1920);
    const int height = window_descriptor.height > 0 ? window_descriptor.height : (video_mode ? video_mode->height : 1080);

    if (video_mode)
    {
        glfwWindowHint(GLFW_RED_BITS, video_mode->redBits);
        glfwWindowHint(GLFW_GREEN_BITS, video_mode->greenBits);
        glfwWindowHint(GLFW_BLUE_BITS, video_mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, video_mode->refreshRate);
    }

    window = glfwCreateWindow(width, height, window_descriptor.title, nullptr, nullptr);
    if (!window && graphics_api == WindowGraphicsAPI::OpenGL)
    {
        B3D_LOG_WARNING("Modern OpenGL context failed. Trying the legacy context.");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_FALSE);
        window = glfwCreateWindow(width, height, window_descriptor.title, nullptr, nullptr);
    }

    if (!window)
    {
        B3D_LOG_ERROR("Failed to create GLFW window.");
        shutdown();
        return false;
    }

    if (graphics_api == WindowGraphicsAPI::OpenGL)
    {
        glfwMakeContextCurrent(window);
    }
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);
    glfwSetScrollCallback(window, [](GLFWwindow*, double x, double y)
    {
        if (scroll_callback)
        {
            scroll_callback(x, y);
        }
    });
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow*, int width, int height)
    {
        if (framebuffer_size_callback)
        {
            framebuffer_size_callback(width, height);
        }
    });

    set_icon((std::string(BAK3D_ASSETS_DIR) + "/editor/bak3d_icon.png").c_str());

    B3D_LOG_INFO("Platform window initialized.");
    return true;
}

void Window::shutdown()
{
    scroll_callback = nullptr;
    framebuffer_size_callback = nullptr;
    
    if (window)
    {
        glfwDestroyWindow(window);
    }

    window = nullptr;
    monitor = nullptr;
    video_mode = nullptr;

    if (glfw_initialized)
    {
        glfwTerminate();
    }

    glfw_initialized = false;
}

void Window::poll_events()
{
    if (glfw_initialized)
    {
        glfwPollEvents();
    }
}

bool Window::should_close()
{
    return !window || glfwWindowShouldClose(window);
}

void Window::set_cursor_captured(const bool captured)
{
    if (window)
    {
        glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }
}

void Window::set_scroll_callback(const ScrollCallback callback)
{
    scroll_callback = callback;
}

void Window::set_framebuffer_size_callback(const FramebufferSizeCallback callback)
{
    framebuffer_size_callback = callback;
}

bool Window::is_left_mouse_down()
{
    return window && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
}

bool Window::is_key_down(const WindowKey key)
{
    return is_glfw_key_down(to_glfw_key(key));
}

bool Window::is_glfw_key_down(const int key)
{
    return window && key >= GLFW_KEY_SPACE && key <= GLFW_KEY_LAST && glfwGetKey(window, key) == GLFW_PRESS;
}

void Window::get_cursor_position(double& x, double& y)
{
    x = y = 0.0;
    if (window)
    {
        glfwGetCursorPos(window, &x, &y);
    }
}

void Window::get_size(int& width, int& height)
{
    width = height = 0;
    if (window)
    {
        glfwGetWindowSize(window, &width, &height);
    }
}

void Window::get_framebuffer_size(int& width, int& height)
{
    width = height = 0;
    if (window)
    {
        glfwGetFramebufferSize(window, &width, &height);
    }
}

double Window::time_seconds()
{
    return glfw_initialized ? glfwGetTime() : 0.0;
}

GLFWwindow* Window::get_glfw_window()
{
    return window;
}
GLFWmonitor* Window::get_monitor()
{
    return monitor;
}
const GLFWvidmode* Window::get_video_mode()
{
    return video_mode;
}

void* Window::get_native_window()
{
#ifdef _WIN32
    return window ? glfwGetWin32Window(window) : nullptr;
#else
    return nullptr;
#endif
}

void Window::set_icon(const char* path)
{
    if (!window || !path)
    {
        return;
    }

    GLFWimage image {};
    image.pixels = stbi_load(path, &image.width, &image.height, nullptr, 4);
    if (!image.pixels)
    {
        B3D_LOG_WARNING("Failed to load window icon '%s'.", path);
        return;
    }
    
    glfwSetWindowIcon(window, 1, &image);
    stbi_image_free(image.pixels);
}
