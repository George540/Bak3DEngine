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

#include <imgui.h>

#include <map>
#include <memory>
#include <string>

#include "Panel/editor_panel.h"

constexpr static const char* ENGINE_VERSION = "Bak3D Engine v1.3";

/*
 * Static class for processing the ImGui Editor side of the engine.
 */
class Bak3DEditor
{
public:
    static void initialize();
    static void update();
    static void shutdown();

    static float get_editor_lifetime();
    static std::map<std::string, std::shared_ptr<EditorPanel>> get_panels();
    static std::shared_ptr<EditorPanel> get_panel(const std::string& name);
private:
    static void begin_frame();
    static void end_frame();

    static void set_editor_global_style();
    static void set_obsidian_pulse_style();
    static void set_dark_pastel_style();

    static void update_window();
    static void update_panels(const ImGuiViewport* viewport);
};
