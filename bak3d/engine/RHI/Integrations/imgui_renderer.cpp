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

#include "imgui_renderer.h"

#include <stdexcept>

#include <imgui_impl_opengl3.h>

#include "RHI/Commands/command_list.h"

namespace RHI
{
    // API-specific implementations of the ImGui renderer are hidden only within this scope of thr RHI.
    // The base version is the one exposed for use.
    namespace
    {
        class OpenGLImGuiRenderer final : public RHIImGuiRenderer
        {
        public:
            bool initialize() override
            {
                if (m_initialized)
                {
                    return true;
                }

                m_initialized = ImGui_ImplOpenGL3_Init();
                return m_initialized;
            }

            void shutdown() override
            {
                if (m_initialized)
                {
                    ImGui_ImplOpenGL3_Shutdown();
                    m_initialized = false;
                }
            }

            void new_frame() override
            {
                require_initialized();
                ImGui_ImplOpenGL3_NewFrame();
            }

            void render_draw_data(RHICommandList& command_list, ImDrawData* draw_data) override
            {
                require_initialized();

                if (!draw_data)
                {
                    throw std::invalid_argument("ImGui draw data cannot be null.");
                }
                if (!command_list.is_inside_render_pass())
                {
                    throw std::logic_error("Render ImGui draw data inside the swapchain render pass.");
                }

                ImGui_ImplOpenGL3_RenderDrawData(draw_data);
                command_list.invalidate_bindings();
            }

            ~OpenGLImGuiRenderer() override
            {
                shutdown();
            }

        private:
            void require_initialized() const
            {
                if (!m_initialized)
                {
                    throw std::logic_error("Initialize the ImGui renderer before use.");
                }
            }

            bool m_initialized = false;
        };
    }

    std::unique_ptr<RHIImGuiRenderer> RHIImGuiRenderer::create(const RHIBackendType backend_type)
    {
        switch (backend_type)
        {
            case RHIBackendType::OpenGL: return std::make_unique<OpenGLImGuiRenderer>();
            case RHIBackendType::D3D12:
            case RHIBackendType::D3D11:
            case RHIBackendType::Vulkan:
            case RHIBackendType::Metal4: return nullptr; // Add the matching ImGui renderer adapter with each backend.
        }
        return nullptr;
    }
}
