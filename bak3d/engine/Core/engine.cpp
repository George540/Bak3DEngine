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

#include "engine.h"

#include "command_line.h"
#include "editor.h"
#include "global_settings.h"

#include "Common/logger.h"

#include "Asset/asset_manager.h"
#include "Asset/file_loader.h"

#include "Input/event_manager.h"
#include "Input/renderdoc_manager.h"
#include "Platform/window.h"

#include <string>

#include "Renderer/renderer.h"
#include "Renderer/PostProcessor/post_processor.h"

#include "Scene/scene_manager.h"

namespace
{
    bool is_viewport_fullscreen = false;
    bool was_viewport_fullscreen_button_down = false;

    bool is_main_framebuffer_valid()
    {
        int framebuffer_width = 0, framebuffer_height = 0;
        Window::get_framebuffer_size(framebuffer_width, framebuffer_height);
        if (framebuffer_width <= 0 || framebuffer_height <= 0)
        {
            return false;
        }
        return true;
    }

    void update_fullscreen_viewport()
    {
        const bool viewport_fullscreen_button_down = Window::is_key_down(WindowKey::F11);
        if (viewport_fullscreen_button_down && !was_viewport_fullscreen_button_down)
        {
            is_viewport_fullscreen = !is_viewport_fullscreen;
            EventManager::set_camera_looking(false);
        }
        was_viewport_fullscreen_button_down = viewport_fullscreen_button_down;

        if (!is_viewport_fullscreen)
        {
            return;
        }

        int width = 0, height = 0;
        Window::get_framebuffer_size(width, height);
        if (width <= 0 || height <= 0)
        {
            return;
        }

        EventManager::set_viewport_width(width);
        EventManager::set_viewport_height(height);
        EventManager::set_scrolling_enabled(true);
        EventManager::set_camera_looking(Window::is_left_mouse_down());
    }
}

void Bak3DEngine::Initialize()
{
    Logger::initialize();
    FileLoader::initialize();
    RenderDocManager::initialize();
    GlobalSettings::initialize();
    Window::initialize();
    EventManager::initialize();
    Renderer::initialize();
    AssetManager::initialize();
    PostProcessor::initialize();
    Bak3DEditor::initialize();
    SceneManager::initialize();

    B3D_LOG_INFO("Engine initialized.");
}

void Bak3DEngine::Update()
{
    do
    {
        Window::poll_events();

        EventManager::begin_update();
        
        EventManager::update();
        update_fullscreen_viewport();
        SceneManager::update();

        if (!is_main_framebuffer_valid())
        {
            continue;
        }

        RenderDocManager::begin_frame();

        Renderer::begin_frame();
        Renderer::draw_frame();
        Renderer::end_frame();
        if (is_viewport_fullscreen)
        {
            Renderer::blit_to_screen();
        }

        RenderDocManager::end_frame();

        if (!is_viewport_fullscreen)
        {
            Bak3DEditor::update();
        }

        Renderer::present();
    } while (EventManager::is_exit_requested() == false);
}

void Bak3DEngine::Shutdown()
{
    SceneManager::shutdown();
    Bak3DEditor::shutdown();
    PostProcessor::shutdown();
    Renderer::shutdown();
    AssetManager::shutdown();
    EventManager::shutdown();
    Window::shutdown();
    GlobalSettings::shutdown();
    FileLoader::shutdown();
    Logger::shutdown();
    RenderDocManager::shutdown();
}
