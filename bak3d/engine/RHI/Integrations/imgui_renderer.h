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

#include <memory>

#include "RHI/Backends/rhi_backend.h"

struct ImDrawData;

namespace RHI
{
    class RHICommandList;

    /**
     * ImGui's renderer-side adapter for the rest of the engine.
     * Application still owns the ImGui context and platform backend.
     */
    class RHIImGuiRenderer
    {
    public:
        virtual ~RHIImGuiRenderer() = default;

        virtual bool initialize() = 0;
        virtual void shutdown() = 0;

        virtual void new_frame() = 0;
        virtual void render_draw_data(RHICommandList& command_list, ImDrawData* draw_data) = 0; // Called while the command list has an active graphics pass targeting the presentation surface.

        static std::unique_ptr<RHIImGuiRenderer> create(RHIBackendType backend_type);
    };
}
