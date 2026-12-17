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

#include "scene_manager.h"

#include "Common/logger.h"

#include "Input/event_manager.h"

namespace
{
    // One instance for now. Could potentially make multiple viewport scenes or render capture scenes.
    Scene* scene = nullptr;

    Scene* asset_preview_scene = nullptr;
}

void SceneManager::initialize()
{
    scene = new Scene();
    asset_preview_scene = new Scene(true);
    asset_preview_scene->capture_all_asset_previews();

    B3D_LOG_INFO("Scene Manager initialized with one Scene instance...");
}

void SceneManager::update()
{
    const float frame_time_dt = EventManager::get_frame_time();
    scene->update(frame_time_dt);
}

void SceneManager::shutdown()
{
    scene = nullptr;
    delete asset_preview_scene;
    asset_preview_scene = nullptr;
}

Scene* SceneManager::get_current_scene()
{
    return scene;
}

Scene* SceneManager::get_asset_preview_scene()
{
    return asset_preview_scene;
}
