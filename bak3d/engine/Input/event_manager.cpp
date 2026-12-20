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


#include "event_manager.h"
#include "Platform/window.h"

#include <cstdlib>

double EventManager::last_frame_time = 0.0;
double EventManager::last_frame_time_fps = 0.0;
float EventManager::frame_time = 0.0f;
float EventManager::frame_time_max = 0.0f;
int EventManager::nb_frames = 0;
int EventManager::frames_per_second = 0;
double EventManager::mouse_pos_x = 0.0;
double EventManager::mouse_pos_y = 0.0;
double EventManager::last_mouse_position_x = 0.0;
double EventManager::last_mouse_position_y = 0.0;
double EventManager::delta_x = 0.0;
double EventManager::delta_y = 0.0;
double EventManager::camera_scroll_offset = 0.0;
float EventManager::mouse_sensitivity = 0.1f;
int EventManager::m_viewport_width = 1920;
int EventManager::m_viewport_height = 1080;
bool EventManager::is_camera_looking_enabled = false;
bool EventManager::is_scrolling_enabled = false;

void EventManager::initialize()
{
    last_frame_time = last_frame_time_fps = Window::time_seconds();
    frame_time = 0.0f;
    nb_frames = frames_per_second = 0;
    delta_x = delta_y = camera_scroll_offset = 0.0;
    Window::get_cursor_position(mouse_pos_x, mouse_pos_y);
    last_mouse_position_x = mouse_pos_x;
    last_mouse_position_y = mouse_pos_y;
    Window::set_scroll_callback(on_scroll);
}

void EventManager::shutdown()
{
    Window::set_scroll_callback(nullptr);
    if (is_camera_looking_enabled) Window::set_cursor_captured(false);
    is_camera_looking_enabled = is_scrolling_enabled = false;
}

void EventManager::begin_update()
{
    Window::get_cursor_position(mouse_pos_x, mouse_pos_y);
}

void EventManager::update()
{
    delta_x = is_camera_looking_enabled ? mouse_pos_x - last_mouse_position_x : 0.0;
    delta_y = is_camera_looking_enabled ? last_mouse_position_y - mouse_pos_y : 0.0;
    last_mouse_position_x = mouse_pos_x;
    last_mouse_position_y = mouse_pos_y;

    const double time_now = Window::time_seconds();
    ++nb_frames;
    frame_time = static_cast<float>(time_now - last_frame_time);

    const double interval = time_now - last_frame_time_fps;
    if (interval >= 1.0)
    {
        frames_per_second = static_cast<int>(nb_frames / interval);
        nb_frames = 0;
        last_frame_time_fps = time_now;
    }

    last_frame_time = time_now;
}

bool EventManager::is_exit_requested()
{
    return Window::should_close() || Window::is_key_down(WindowKey::Escape);
}

GLFWwindow* EventManager::get_window()
{
    return Window::get_glfw_window();
}

GLFWmonitor* EventManager::get_monitor()
{
    return Window::get_monitor();
}

const GLFWvidmode* EventManager::get_vid_mode()
{
    return Window::get_video_mode();
}

int EventManager::get_window_width()
{
    int w, h;
    Window::get_size(w, h);
    return w;
}

int EventManager::get_window_height()
{
    int w, h;
    Window::get_size(w, h);
    return h;
}

float EventManager::get_window_aspect_ratio()
{
    int w, h;
    Window::get_size(w, h);
    return h > 0 ? static_cast<float>(w) / static_cast<float>(h) : 0.0f;
}

float EventManager::get_frame_time()
{
    return frame_time;
}

float EventManager::get_frame_time_max()
{
    return frame_time_max;
}

void EventManager::set_frame_time_max(const float value)
{
    frame_time_max = value;
}

int EventManager::get_frames_per_second()
{
    return frames_per_second;
}

double EventManager::get_mouse_motion_x()
{
    return delta_x;
}

double EventManager::get_mouse_motion_y()
{
    return delta_y;
}

double EventManager::get_camera_scroll_offset()
{
    const double offset = camera_scroll_offset;
    camera_scroll_offset = 0.0;
    return offset;
}

bool EventManager::is_camera_looking()
{
    return is_camera_looking_enabled;
}

void EventManager::set_camera_looking(const bool enabled)
{
    if (is_camera_looking_enabled == enabled)
    {
        return;
    }

    is_camera_looking_enabled = enabled;
    last_mouse_position_x = mouse_pos_x;
    last_mouse_position_y = mouse_pos_y;
    delta_x = delta_y = 0.0;

    Window::set_cursor_captured(enabled);
}

void EventManager::enable_mouse_cursor()
{
    Window::set_cursor_captured(false);
}

void EventManager::disable_mouse_cursor()
{
    Window::set_cursor_captured(true);
}

float EventManager::get_random_float(const float min, const float max)
{
    return min + (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * (max - min);
}

void EventManager::on_scroll(double, const double y)
{
    if (is_scrolling_enabled) camera_scroll_offset += y;
}

void EventManager::set_scrolling_enabled(const bool enabled)
{
    is_scrolling_enabled = enabled;
}

bool EventManager::is_key_down(const int key)
{
    return Window::is_glfw_key_down(key);
}

bool EventManager::is_key_moving_forward_down()
{
    return Window::is_key_down(WindowKey::W);
}

bool EventManager::is_key_moving_back_down()
{
    return Window::is_key_down(WindowKey::S);
}

bool EventManager::is_key_moving_right_down()
{
    return Window::is_key_down(WindowKey::D);
}

bool EventManager::is_key_moving_left_down()
{
    return Window::is_key_down(WindowKey::A);
}

bool EventManager::is_key_moving_up_down()
{
    return Window::is_key_down(WindowKey::Q);
}

bool EventManager::is_key_moving_down_down()
{
    return Window::is_key_down(WindowKey::E);
}

bool EventManager::is_delete_key_down()
{
    return Window::is_key_down(WindowKey::Delete);
}
