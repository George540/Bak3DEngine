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

struct GLFWwindow;
struct GLFWmonitor;
struct GLFWvidmode;

enum class WindowGraphicsAPI
{
    OpenGL,
    None
};

/**
 * General wrapper for different Windows keys instead of relying on directly into the API's input enum structure.
 */
enum class WindowKey
{
    Escape,
    Delete,
    W,
    A,
    S,
    D,
    Q,
    E,
    F11,
    F12
};

struct WindowDescriptor
{
    const char* title = "Bak3D Engine";
    int width = 0;  // 0 uses the primary monitor's video mode
    int height = 0;
    WindowGraphicsAPI graphics_api = WindowGraphicsAPI::OpenGL;
    bool maximized = true;
};

/**
 * Owns the windows management API (GLFW) and the window entity itself.
* @TODO: Run this on a platform thread
 */
class Window
{
public:
    using ScrollCallback = void (*)(double x, double y);
    using FramebufferSizeCallback = void (*)(int width, int height);

    static bool initialize(const WindowDescriptor& window_descriptor = {});
    static void shutdown();
    static bool should_close();

    static void poll_events();
    
    static void set_cursor_captured(bool captured);
    static void set_scroll_callback(ScrollCallback callback);
    static void set_framebuffer_size_callback(FramebufferSizeCallback callback);

    static bool is_left_mouse_down();
    static bool is_key_down(WindowKey key);
    static bool is_glfw_key_down(int key);
    static void get_cursor_position(double& x, double& y);
    static void get_size(int& width, int& height);
    static void get_framebuffer_size(int& width, int& height);
    static double time_seconds();

    static GLFWwindow* get_glfw_window();
    static GLFWmonitor* get_monitor();
    static const GLFWvidmode* get_video_mode();
    static void* get_native_window(); // HWND on Windows, nullptr on unsupported platforms.

private:
    static void set_icon(const char* path);
};
