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

#include <optional>

#include "renderer_descriptors.h"

#include "Buffers/data_buffer.h"
#include "Buffers/frame_buffer.h"

#include "Core/global_settings.h"

#include "RHI/Backends/rhi_backend.h"

struct GLFWwindow;
namespace RHI
{
	class RHISwapchain;
}

/**
 * Complete Render frame data structure. Kind of like a scene structure.
 */
struct RenderFrame
{
	RenderView view;
	std::vector<RenderLight> lights;
};

struct ImDrawData;

/**
 * Static class for managing everything rendering related, whether triggered by code or by the user.
 */
class Renderer
{
public:
	static void initialize();
	static void shutdown();

	static void begin_frame();
	static void draw_frame();
	static void end_frame();

	static void present();
	static void set_vsync(bool enabled);

	static void draw_quad();

	static GLuint process_asset_captures();

	// Buffers
	static GLFWwindow* get_window() { return r_window; }
	static MultisampleFrameBuffer* get_msaa_frame_buffer() { return r_msaa_fbo.get(); }
	static FrameBuffer* get_main_frame_buffer() { return r_viewport_fbo.get(); }
	static FrameBuffer* get_preview_buffer() { return r_preview_fbo.get(); }
	static FrameBuffer* get_debug_view_buffer() { return r_dbo.get(); }
	static GBufferFrameBuffer* get_gbuffer() { return r_gbuffer_fbo.get(); }
	static WBOITFrameBuffer* get_wboit_frame_buffer() { return r_wboit_fbo.get(); }

	// Render Frame
	static void submit_frame(RenderFrame&& frame);
	static const RenderFrame& get_render_frame() { return r_frame; }
	static void set_render_view(const RenderView& view);
	static void set_render_lights(const std::vector<RenderLight>& lights);

	// Page Data
	static PagesData get_pages_data();
	static void set_pages_data(const PagesData& pages_data);

	// ImGui Editor
	static bool initialize_editor();
	static void shutdown_editor();
	static void editor_new_frame();
	static void render_editor(ImDrawData* draw_data);

	static void on_framebuffer_size_callback(int new_width, int new_height);
	static void blit_to_screen();

private:
	static void initialize_buffers();
	static void resize_framebuffers(int width, int height);

	static GLFWwindow* r_window;
	static std::unique_ptr<RHIBackend> r_backend;
	static std::unique_ptr<RHISwapchain> r_swapchain;
	static std::optional<RHIPresentMode> r_pending_present_mode;
	static std::optional<std::pair<int, int>> r_pending_framebuffer_size;

	static std::unique_ptr<MultisampleFrameBuffer> r_msaa_fbo;
	static std::unique_ptr<FrameBuffer> r_viewport_fbo;
	static std::unique_ptr<FrameBuffer> r_game_view_fbo;
	static std::unique_ptr<FrameBuffer> r_dbo;
	static std::unique_ptr<GBufferFrameBuffer> r_gbuffer_fbo;
	static std::unique_ptr<WBOITFrameBuffer> r_wboit_fbo;

	static std::unique_ptr<UniformBuffer> r_camera_view_ubo;
	static std::unique_ptr<UniformBuffer> r_debug_view_ubo;

	static std::unique_ptr<FrameBuffer> r_preview_fbo;

	static RenderFrame r_frame;
};
