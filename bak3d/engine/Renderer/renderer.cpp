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

#include "renderer.h"

#include <iostream>
#include <filesystem>


#include <glm/gtc/type_ptr.hpp>

#include "RHI/Backends/opengl_backend.h"
#include "RHI/Platform/glfw_surface.h"
#include "RHI/Presentation/swapchain.h"

#include "imgui.h"

#include "debug_scope.h"
#include "light_renderer.h"
#include "renderer_pass.h"
#include "renderer_resources.h"
#include "shadow_renderer.h"

#include "Common/logger.h"

#include "Input/event_manager.h"
#include "Platform/window.h"

#include "PostProcessor/post_processor.h"

#include "Resources/mesh_data.h"
#include "RHI/Commands/command_list.h"
#include "RHI/Integrations/imgui_renderer.h"

#include "Scene/scene.h"
#include "Scene/scene_manager.h"

using namespace std;

// Renderer
GLFWwindow* Renderer::r_window = nullptr;
unique_ptr<RHIBackend> Renderer::r_backend;
unique_ptr<RHISwapchain> Renderer::r_swapchain;
optional<RHIPresentMode> Renderer::r_pending_present_mode;
optional<pair<int, int>> Renderer::r_pending_framebuffer_size;
unique_ptr<MultisampleFrameBuffer> Renderer::r_msaa_fbo;
unique_ptr<FrameBuffer> Renderer::r_viewport_fbo;
unique_ptr<FrameBuffer> Renderer::r_game_view_fbo;
unique_ptr<FrameBuffer> Renderer::r_preview_fbo;
unique_ptr<FrameBuffer> Renderer::r_dbo;
unique_ptr<UniformBuffer> Renderer::r_camera_view_ubo;
unique_ptr<UniformBuffer> Renderer::r_debug_view_ubo;
unique_ptr<GBufferFrameBuffer> Renderer::r_gbuffer_fbo;
unique_ptr<WBOITFrameBuffer> Renderer::r_wboit_fbo;

RenderFrame Renderer::r_frame;

namespace
{
	PagesData m_pages_data = PagesData();

	MeshRef m_screen_quad;

	unique_ptr<RHIImGuiRenderer> m_imgui;
	RHICommandList m_commands;
}

void Renderer::initialize()
{
	r_window = EventManager::get_window();
	r_backend = make_unique<OpenGLBackend>();
	int framebuffer_width = 0, framebuffer_height = 0;
	Window::get_framebuffer_size(framebuffer_width, framebuffer_height);
	if (!r_backend->initialize(make_rhi_glfw_surface(r_window, framebuffer_width, framebuffer_height)))
	{
		B3D_LOG_ERROR("Failed to initialize the rendering backend.");
		exit(-1);
	}

	RHI::RHISwapchainDescriptor swapchain_desc;
	swapchain_desc.width = framebuffer_width;
	swapchain_desc.height = framebuffer_height;
	swapchain_desc.present_mode = GlobalSettings::get_global_setting_value<bool>(GlobalSettingOption::Vsync)
		? RHI::RHIPresentMode::VSync : RHI::RHIPresentMode::Immediate;
	r_swapchain = make_unique<RHI::RHISwapchain>(swapchain_desc);
	Window::set_framebuffer_size_callback(on_framebuffer_size_callback);

	initialize_buffers();
	const RHICapabilities& capabilities = r_backend->get_capabilities();
	B3D_LOG_WARNING("----------OpenGL Limitations----------");
	B3D_LOG_WARNING("Maximum work groups: %d x %d x %d", capabilities.max_compute_work_group_count[0], capabilities.max_compute_work_group_count[1], capabilities.max_compute_work_group_count[2]);
	B3D_LOG_WARNING("Maximum work group size: %d x %d x %d", capabilities.max_compute_work_group_size[0], capabilities.max_compute_work_group_size[1], capabilities.max_compute_work_group_size[2]);
	B3D_LOG_WARNING("Maximum compute invocations: %d", capabilities.max_compute_work_group_invocations);
	B3D_LOG_WARNING("Geometry shader limits: %d output vertices, %d output components, %d invocations", capabilities.max_geometry_output_vertices, capabilities.max_geometry_output_components, capabilities.max_geometry_shader_invocations);
	B3D_LOG_WARNING("--------------------------------------");

	LightRenderer::initialize();
	ShadowRenderer::initialize();

	// Initialize built-in rendering resources (default meshes, etc)
	RenderResources::initialize_builtin_mesh_resources();

	// Initialize screen quad for different render passes
	m_screen_quad = RenderResources::get_mesh("Quad");

	B3D_LOG_INFO("Renderer Initialized");
}

void Renderer::begin_frame()
{
	// The swapchain follows the window
	if (r_pending_framebuffer_size)
	{
		const auto [width, height] = *r_pending_framebuffer_size;
		r_swapchain->resize(width, height);
		r_pending_framebuffer_size.reset();
	}

	// Offscreen targets follow the Viewport panel
	const int panel_width = EventManager::get_viewport_width();
	const int panel_height = EventManager::get_viewport_height();
	if (panel_width > 0 && panel_height > 0
		&& (panel_width != static_cast<int>(r_viewport_fbo->get_width())
			|| panel_height != static_cast<int>(r_viewport_fbo->get_height())))
	{
		resize_framebuffers(panel_width, panel_height);
	}

	if (r_pending_present_mode)
	{
		r_swapchain->set_present_mode(*r_pending_present_mode);
		r_pending_present_mode.reset();
	}
	r_swapchain->acquire_next_image();
	r_debug_view_ubo->bind();
	r_debug_view_ubo->bind_buffer_sub_data(&m_pages_data, PAGES_DATA_SIZE, 0);
	r_debug_view_ubo->bind_to_binding_point(2);
	r_debug_view_ubo->unbind();
}

void Renderer::draw_frame()
{
	const auto view_mode = static_cast<DebugViewMode>(GlobalSettings::get_global_setting_value<int>(GlobalSettingOption::ViewMode));
	const bool debug_view_active = view_mode != DebugViewMode::Lit;
	const bool post_process_enabled = GlobalSettings::get_global_setting_value<bool>(GlobalSettingOption::PostProcessing_Enabled);

	// ------------------------------------------------------------
	// Shadow Depth Pass: Prepare shadow maps for lights
	// ------------------------------------------------------------
	RendererPasses::render_pass_light_culling();
	RendererPasses::render_pass_shadow_map();

	// ------------------------------------------------------------
	// GBuffer Pass: Deferred Opaque, single sampled
	// ------------------------------------------------------------
	r_gbuffer_fbo->bind();
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	RendererPasses::render_pass_gbuffer();

	// ------------------------------------------------------------
	// Deferred Rendering: Resolve into main
	// ------------------------------------------------------------
	r_viewport_fbo->bind();
	glClearColor(0.133f, 0.168f, 0.2f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT); // depth/stencil already holds GBuffer's values, don't touch them
	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	RendererPasses::render_pass_deferred_lighting();
	glDepthMask(GL_TRUE);

	// ------------------------------------------------------------
	// Forward+ Rendering: Depth testing against the shader depth buffer
	// ------------------------------------------------------------
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	if (!debug_view_active || !post_process_enabled)
	{
		RendererPasses::render_pass_debug_geometry();
	}
	RendererPasses::render_pass_forward_opaque();

	if (!debug_view_active)
	{
		RendererPasses::render_pass_skybox();
		RendererPasses::render_pass_sprites();
	}

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);

	if (debug_view_active)
	{
		RendererPasses::render_pass_debug_view();
		return;
	}

	// ------------------------------------------------------------
	// Forward+ Rendering: Transparency, Post Processing, Overlays
	// ------------------------------------------------------------
	RendererPasses::render_pass_transparency();

	if (post_process_enabled)
	{
		RendererPasses::render_pass_post_processing();
	}

	RendererPasses::render_pass_editor_overlays();
}

void Renderer::end_frame()
{
	r_viewport_fbo->unbind();
}

void Renderer::present()
{
	r_swapchain->present();
}

void Renderer::set_vsync(const bool enabled)
{
	// Editor can change this while a frame is acquired.
	r_pending_present_mode = enabled ? RHIPresentMode::VSync : RHIPresentMode::Immediate;
}

void Renderer::draw_quad()
{
	if (m_screen_quad.is_valid())
	{
		m_screen_quad->draw();
	}
}

GLuint Renderer::process_asset_captures()
{
	Scene* preview_scene = SceneManager::get_asset_preview_scene();
	if (!preview_scene || !r_preview_fbo)
	{
		return 0;
	}

	set_render_view(r_frame.view);
	LightRenderer::update_and_upload_data(r_frame.lights, r_frame.view, false);

	r_preview_fbo->bind();
	glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_CULL_FACE);

	for (const Mesh* mesh : preview_scene->get_all_meshes())
	{
		mesh->draw();
	}

	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_TEST);

	// Copy into a per-model texture
	GLuint thumbnail_id = 0;
	glGenTextures(1, &thumbnail_id);
	glBindTexture(GL_TEXTURE_2D, thumbnail_id);
	glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 0, 0, PREVIEW_THUMBNAIL_SIZE, PREVIEW_THUMBNAIL_SIZE, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // no mipmaps (must not use default filter)
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);

	r_preview_fbo->unbind();
	return thumbnail_id;
}

void Renderer::shutdown()
{
	Window::set_framebuffer_size_callback(nullptr);

	RenderResources::shutdown();
	ShadowRenderer::shutdown();
	LightRenderer::shutdown();

	r_window = nullptr;

	m_screen_quad = nullptr;   

	r_dbo.reset();
	r_game_view_fbo.reset();
	r_msaa_fbo.reset();
	r_camera_view_ubo.reset();
	r_debug_view_ubo.reset();
	r_gbuffer_fbo.reset();
	r_wboit_fbo.reset();
	r_preview_fbo.reset();
	r_viewport_fbo.reset();
	r_swapchain.reset();
	r_pending_present_mode.reset();
	r_pending_framebuffer_size.reset();
	if (r_backend)
	{
		r_backend->shutdown();
		r_backend.reset();
	}
}

void Renderer::submit_frame(RenderFrame&& frame)
{
	r_frame = move(frame);
	set_render_view(r_frame.view);
}

void Renderer::set_render_view(const RenderView& view)
{
	if (!r_camera_view_ubo)
	{
		return;
	}

	const CameraViewGPUData gpu_data{ .projection = view.projection, .view = view.view, .position = glm::vec4(view.position, 1.0f) };

	r_camera_view_ubo->bind();
	r_camera_view_ubo->bind_buffer_sub_data(&gpu_data, sizeof(gpu_data), 0);
	r_camera_view_ubo->unbind();
	r_camera_view_ubo->bind_to_binding_point(CAMERA_UBO_BINDING);

	r_frame.view = view;
}

void Renderer::set_render_lights(const vector<RenderLight>& lights)
{
	r_frame.lights = lights;
}

PagesData Renderer::get_pages_data()
{
	return m_pages_data;
}

void Renderer::set_pages_data(const PagesData& pages_data)
{
	m_pages_data = pages_data;
}

bool Renderer::initialize_editor()
{
	m_imgui = RHIImGuiRenderer::create(r_backend->get_type());
	if (!m_imgui || !m_imgui->initialize())
	{
		B3D_LOG_ERROR("Failed to initialize the RHI ImGui renderer.");
		m_imgui.reset();
		return false;
	}
	return true;
}

void Renderer::shutdown_editor()
{
	m_imgui.reset();
}

void Renderer::editor_new_frame()
{
	m_imgui->new_frame();
}

void Renderer::render_editor(ImDrawData* draw_data)
{
	DebugScopeGroup scope("ImGui Pass");

	RHIRenderPassDescriptor pass;
	pass.debug_name = "ImGui";
	pass.swapchain = r_swapchain->get_handle();
	pass.width = r_swapchain->get_width();
	pass.height = r_swapchain->get_height();
	pass.clear_flags = RHIClearFlags::Color;
	pass.srgb_write = false;

	m_commands.begin();
	m_commands.begin_render_pass(pass);
	m_imgui->render_draw_data(m_commands, draw_data);
	m_commands.end_render_pass();
	m_commands.end();
}

void Renderer::on_framebuffer_size_callback(const int new_width, const int new_height)
{
	if (new_width <= 0 || new_height <= 0)
	{
		return;
	}
	// GLFW may deliver a resize while a frame is acquired.
	r_pending_framebuffer_size = pair(new_width, new_height);
}

void Renderer::blit_to_screen()
{
	const bool lit = GlobalSettings::get_global_setting_value<int>(GlobalSettingOption::ViewMode) == static_cast<int>(DebugViewMode::Lit);
	const FrameBuffer* source = lit ? r_viewport_fbo.get() : r_dbo.get();
	const int width = static_cast<int>(source->get_width());
	const int height = static_cast<int>(source->get_height());

	glBlitNamedFramebuffer(source->get_id(), 0,
		0, 0, width, height,
		0, 0, width, height,
		GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void Renderer::resize_framebuffers(const int new_width, const int new_height)
{
	r_viewport_fbo->resize(new_width, new_height);
	r_game_view_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_msaa_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_dbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_gbuffer_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_wboit_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	PostProcessor::resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
}

void Renderer::initialize_buffers()
{
	int framebuffer_width = 0;
	int framebuffer_height = 0;
	Window::get_framebuffer_size(framebuffer_width, framebuffer_height);

	// ========== FRAME BUFFERS ==========

	// Base Frame Buffer (also creates global depth attachment)
	r_viewport_fbo = make_unique<FrameBuffer>(
		0,
		nullptr,
		framebuffer_width,
		framebuffer_height,
		GL_NONE,
		true,
		"Framebuffer_Base");

	// Game View Frame Buffer (Very similar to Viewport FBO, minus overlays)
	r_game_view_fbo = make_unique<FrameBuffer>(
		0,
		nullptr,
		framebuffer_width,
		framebuffer_height,
		GL_NONE,
		r_viewport_fbo->get_depth_texture(),
		"GameView_Output");

	// Asset Preview Frame Buffer
	r_preview_fbo = make_unique<FrameBuffer>(
		0,
		nullptr,
		PREVIEW_THUMBNAIL_SIZE,
		PREVIEW_THUMBNAIL_SIZE,
		GL_NONE,
		true,
		"Framebuffer_Preview");

	// Camera View Uniform Buffer
	r_camera_view_ubo =
	make_unique<UniformBuffer>(
		sizeof(CameraViewGPUData),
		nullptr,
		0,
		GL_DYNAMIC_DRAW);

	// Debug View Frame Buffer: translate non-color attachments such as depth and AO into colored attachments)
	r_dbo = make_unique<FrameBuffer>(
		framebuffer_width,
		framebuffer_height,
		r_viewport_fbo->get_depth_texture(),
		"DebugView_Output");

	// MSAA Frame Buffer: Anti-Aliasing buffer on the rasterization level (before post-processing)
	r_msaa_fbo = make_unique<MultisampleFrameBuffer>(
		framebuffer_width,
		framebuffer_height,
		4,
		"Framebuffer_Base_MSAA");

	// WBOIT Frame Buffer: Used for transparency accumulation and revealage geometry
	r_wboit_fbo = make_unique<WBOITFrameBuffer>(
		framebuffer_width,
		framebuffer_height,
		r_viewport_fbo->get_depth_texture(),
		"WBOIT_Transparency"
		);

	r_gbuffer_fbo = make_unique<GBufferFrameBuffer>(
		framebuffer_width,
		framebuffer_height,
		r_viewport_fbo->get_depth_texture(),
		"GBuffer");

	// ========== GLOBAL UNIFORM BUFFERS (owned by the Renderer) ==========

	// Pages Data (Debug View) Uniform Buffer: Store debug data for different debug views and other debugging options
	r_debug_view_ubo = make_unique<UniformBuffer>(PAGES_DATA_SIZE, nullptr, 2, GL_DYNAMIC_DRAW);
}
