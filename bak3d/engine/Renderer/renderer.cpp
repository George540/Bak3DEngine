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

#include <iostream>
#include <filesystem>

#include "renderer.h"

#include "Input/event_manager.h"

#include "imgui.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include "debug_scope.h"
#include "light_renderer.h"
#include "post_processor.h"
#include "renderer_pass.h"
#include "renderer_resources.h"
#include "shadow_renderer.h"
#include "Common/logger.h"
#include "Resources/mesh_data.h"
#include "Scene/scene.h"
#include "Scene/scene_manager.h"

using namespace std;

// Renderer
GLFWwindow* Renderer::r_window = nullptr;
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

#ifdef _DEBUG
constexpr bool IS_OPENGL_DEBUG_VERBOSE = false;
#endif

namespace
{
	vector<LightGPUData> m_scratch_payloads;

	PagesData m_pages_data = PagesData();

	MeshRef m_screen_quad;
}

void Renderer::initialize()
{
	r_window = EventManager::get_window();

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
	{
		B3D_LOG_ERROR("Failed to initialize GLAD");
		exit(-1);
	}
	B3D_LOG_INFO("Initializing GLAD context...");

#ifdef _DEBUG
	if (IS_OPENGL_DEBUG_VERBOSE)
	{
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // callback fires on the same thread/call stack that caused it
		glDebugMessageCallback([](GLenum source, GLenum type, GLuint id, GLenum severity,
								  GLsizei length, const GLchar* message, const void* userParam)
		{
			// Filter noisy notification-severity spam if desired
			if (severity == GL_DEBUG_SEVERITY_LOW || severity == GL_DEBUG_SEVERITY_MEDIUM)
			{
				B3D_LOG_WARNING("[GL WARNING] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
			}
			else if (severity == GL_DEBUG_SEVERITY_HIGH)
			{
				B3D_LOG_ERROR("[GL ERROR] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
			}
			else if (GL_DEBUG_SEVERITY_NOTIFICATION)
			{
				B3D_LOG_INFO("[GL LOG] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
			}
		}, nullptr);
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
	}
#endif

	glfwSetFramebufferSizeCallback(r_window, on_framebuffer_size_callback);

	// Somehow, glewInit triggers a glInvalidEnum... Let's ignore it
	glGetError();

	initialize_buffers();
	query_gpu_limitations();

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
	RenderResources::shutdown();
	ShadowRenderer::shutdown();
	LightRenderer::shutdown();

	r_window = nullptr;

	m_screen_quad = nullptr;   

	r_dbo.reset();
	r_viewport_fbo.reset();
	r_msaa_fbo.reset();
	r_camera_view_ubo.reset();
	r_debug_view_ubo.reset();
	r_gbuffer_fbo.reset();
	r_wboit_fbo.reset();
	r_preview_fbo.reset();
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

void Renderer::on_framebuffer_size_callback(GLFWwindow* window, const int new_width, const int new_height)
{
	if (new_width == 0 || new_height == 0)
	{
		return;
	}
	r_viewport_fbo->resize(new_width, new_height);
	r_msaa_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_dbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_gbuffer_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	r_wboit_fbo->resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
	PostProcessor::resize(new_width, new_height, r_viewport_fbo->get_depth_texture());
}

void Renderer::initialize_buffers()
{
	// ========== FRAME BUFFERS ==========

	// Base Frame Buffer (also creates global depth attachment)
	r_viewport_fbo = make_unique<FrameBuffer>(
		0,
		nullptr,
		EventManager::get_window_width(),
		EventManager::get_window_height(),
		GL_NONE,
		true,
		"Framebuffer_Base");

	// Game View Frame Buffer (Very similar to Viewport FBO, minus overlays)
	r_game_view_fbo = make_unique<FrameBuffer>(
		0,
		nullptr,
		EventManager::get_window_width(),
		EventManager::get_window_height(),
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
		EventManager::get_window_width(),
		EventManager::get_window_height(),
		r_viewport_fbo->get_depth_texture(),
		"DebugView_Output");

	// MSAA Frame Buffer: Anti-Aliasing buffer on the rasterization level (before post-processing)
	r_msaa_fbo = make_unique<MultisampleFrameBuffer>(
		EventManager::get_window_width(),
		EventManager::get_window_height(),
		4,
		"Framebuffer_Base_MSAA");

	// WBOIT Frame Buffer: Used for transparency accumulation and revealage geometry
	r_wboit_fbo = make_unique<WBOITFrameBuffer>(
		EventManager::get_window_width(),
		EventManager::get_window_height(),
		r_viewport_fbo->get_depth_texture(),
		"WBOIT_Transparency"
		);

	r_gbuffer_fbo = make_unique<GBufferFrameBuffer>(
		EventManager::get_window_width(),
		EventManager::get_window_height(),
		r_viewport_fbo->get_depth_texture(),
		"GBuffer");

	// ========== GLOBAL UNIFORM BUFFERS (owned by the Renderer) ==========

	// Pages Data (Debug View) Uniform Buffer: Store debug data for different debug views and other debugging options
	r_debug_view_ubo = make_unique<UniformBuffer>(PAGES_DATA_SIZE, nullptr, 2, GL_DYNAMIC_DRAW);
}

void Renderer::query_gpu_limitations()
{
	int max_compute_work_group_count[3];
	int max_compute_work_group_size[3];
	int max_compute_work_group_invocations;

	for (int index = 0; index < 3; ++index)
	{
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, index, &max_compute_work_group_count[index]);
		glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, index, &max_compute_work_group_size[index]);
	}
	glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &max_compute_work_group_invocations);

	B3D_LOG_WARNING("----------OpenGL Limitations----------");

	B3D_LOG_WARNING("Maximum number of work groups in X dimension %d", max_compute_work_group_count[0]);
	B3D_LOG_WARNING("Maximum number of work groups in Y dimension %d", max_compute_work_group_count[1]);
	B3D_LOG_WARNING("Maximum number of work groups in Z dimension %d", max_compute_work_group_count[2]);

	B3D_LOG_WARNING("Maximum size of a work group in X dimension %d", max_compute_work_group_size[0]);
	B3D_LOG_WARNING("Maximum size of a work group in Y dimension %d", max_compute_work_group_size[1]);
	B3D_LOG_WARNING("Maximum size of a work group in Z dimension %d", max_compute_work_group_size[2]);

	B3D_LOG_WARNING("Number of invocations in a single local work group\nthat may be dispatched to a compute shader: %d", max_compute_work_group_invocations);

	int max_gs_vertices, max_gs_components, max_gs_invocations;
	glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_VERTICES, &max_gs_vertices);
	glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_COMPONENTS, &max_gs_components);
	glGetIntegerv(GL_MAX_GEOMETRY_SHADER_INVOCATIONS, &max_gs_invocations);
	B3D_LOG_WARNING("Geometry shader limits: %d max output vertices, %d max output components, %d max invocations", max_gs_vertices, max_gs_components, max_gs_invocations);

	B3D_LOG_WARNING("----------OpenGL Limitations----------");
}
