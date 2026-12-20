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

#include "rhi_sandbox.h"

// All needed modules to simulate
#include "Common/logger.h"
#include "Core/command_line.h"
#include "Input/event_manager.h"
#include "Input/renderdoc_manager.h"
#include "Platform/window.h"
#include "RHI/Platform/glfw_surface.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <print>
#include <string>
#include <thread>

using namespace std;

namespace
{
    // GLSL 4.60 is used while the sandbox has only the OpenGL backend.
    constexpr const char* triangle_vertex = R"(
#version 460 core
out vec3 color;
const vec2 positions[3] = vec2[3](vec2(-0.7, -0.6), vec2(0.7, -0.6), vec2(0.0, 0.7));
const vec3 colors[3] = vec3[3](vec3(1, 0.2, 0.1), vec3(0.1, 1, 0.3), vec3(0.2, 0.4, 1));
void main()
{
    gl_Position = vec4(positions[gl_VertexID], 0, 1);
    color = colors[gl_VertexID];
}
)";

    constexpr const char* triangle_fragment = R"(
#version 460 core
in vec3 color;
layout(location = 0) out vec4 output_color;
void main() { output_color = vec4(color, 1); }
)";

    constexpr const char* quad_vertex = R"(
#version 460 core
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 texcoord;
out vec2 uv;
void main() { gl_Position = vec4(position, 0, 1); uv = texcoord; }
)";

    constexpr const char* fullscreen_vertex = R"(
#version 460 core
out vec2 uv;
void main()
{
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    uv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0, 1);
}
)";

    constexpr const char* texture_fragment = R"(
#version 460 core
in vec2 uv;
layout(binding = 0) uniform sampler2D image;
layout(location = 0) out vec4 output_color;
void main() { output_color = texture(image, uv); }
)";

    struct QuadVertex
    {
        float position[2];
        float uv[2];
    };
}

bool RHISandbox::initialize()
{
    int width = 0, height = 0;
    Window::get_framebuffer_size(width, height);

    if (width <= 0 || height <= 0)
    {
        B3D_LOG_ERROR("RHI sandbox requires a nonzero framebuffer.");
        return false;
    }

    const auto w = static_cast<uint32_t>(width);
    const auto h = static_cast<uint32_t>(height);
    if (!m_backend.initialize(make_rhi_glfw_surface(Window::get_glfw_window(), w, h)))
    {
        return false;
    }

    m_backend_initialized = true;
    try
    {
        RHISwapchainDescriptor swapchain;
        swapchain.debug_name = "Sandbox swapchain";
        swapchain.width = w;
        swapchain.height = h;
        m_swapchain = make_unique<RHISwapchain>(swapchain);

        create_resources();

        if (m_demo == RHISandboxDemo::RenderGraph)
        {
            build_graph();
        }

        m_drawable = true;
        return true;
    }
    catch (const exception& error)
    {
        B3D_LOG_ERROR("RHI sandbox initialization failed: %s", error.what());
        shutdown();
        return false;
    }
}

void RHISandbox::create_resources()
{
    auto make_pipeline = [this](const char* name, const char* vertex, const char* fragment,
        const RHIVertexInputLayout& input, bool reflect)
    {
        const auto vs = m_pipeline_cache.get_shader(RHIShaderStage::Vertex, vertex, name);
        const auto fs = m_pipeline_cache.get_shader(RHIShaderStage::Fragment, fragment, name);
        RHIPipelineDescriptor desc;
        desc.debug_name = name;
        desc.shader_modules[static_cast<size_t>(RHIShaderStage::Vertex)] = vs->get_handle();
        desc.shader_modules[static_cast<size_t>(RHIShaderStage::Fragment)] = fs->get_handle();
        desc.vertex_input = input;
        desc.cull_mode = RHICullMode::None;
        desc.depth_test = false;
        desc.depth_write = false;
        desc.reflect_bindings = reflect;
        return m_pipeline_cache.get_pipeline(desc);
    };

    if (m_demo != RHISandboxDemo::TexturedQuad)
    {
        m_triangle_pipeline = make_pipeline("Sandbox triangle", triangle_vertex, triangle_fragment, {}, false);
    }

    if (m_demo == RHISandboxDemo::RenderGraph)
    {
        m_texture_pipeline = make_pipeline("Sandbox composite", fullscreen_vertex, texture_fragment, {}, true);
    }

    if (m_demo == RHISandboxDemo::TexturedQuad)
    {
        const QuadVertex vertices[] = {
            {{-0.7f, -0.7f}, {0, 0}}, {{0.7f, -0.7f}, {1, 0}},
            {{0.7f, 0.7f}, {1, 1}}, {{-0.7f, 0.7f}, {0, 1}}
        };

        const uint16_t indices[] = {0, 1, 2, 2, 3, 0};

        RHIVertexInputLayout input;
        input.bindings.push_back({0, sizeof(QuadVertex), 0});
        input.attributes.push_back({0, 0, RHIVertexFormat::Float2, offsetof(QuadVertex, position)});
        input.attributes.push_back({1, 0, RHIVertexFormat::Float2, offsetof(QuadVertex, uv)});

        m_texture_pipeline = make_pipeline("Sandbox textured quad", quad_vertex, texture_fragment, input, true);
        m_vertices = make_unique<VertexBuffer>(sizeof(vertices), vertices);
        m_indices = make_unique<ElementBuffer>(sizeof(indices), indices);

        array<uint8_t, 4 * 4 * 4> pixels {};
        for (size_t y = 0; y < 4; ++y)
        {
            for (size_t x = 0; x < 4; ++x)
            {
                const bool light = (x + y) % 2 == 0;
                const size_t i = (y * 4 + x) * 4;
                pixels[i] = light ? 255 : 30;
                pixels[i + 1] = light ? 180 : 70;
                pixels[i + 2] = light ? 60 : 180;
                pixels[i + 3] = 255;
            }
        }

        RHITextureDescriptor texture;
        texture.debug_name = "Sandbox checkerboard";
        texture.width = texture.height = 4;
        texture.data = pixels.data();
        texture.data_size = pixels.size();
        m_texture = make_unique<RHITexture>(texture);
        RHISamplerDescriptor sampler;
        sampler.min_filter = sampler.mag_filter = RHIFilter::Nearest;
        m_sampler = make_unique<RHISampler>(sampler, "Sandbox checkerboard sampler");

        RHIResourceBindings bindings;
        bindings.set_texture(0, m_texture->get_handle(), m_texture->get_dimension(), m_sampler->get_handle());
        m_quad_bindings = m_descriptor_cache.get(bindings);
    }
}

RHIRenderPassDescriptor RHISandbox::make_pass(const char* name, const uint64_t target) const
{
    RHIRenderPassDescriptor pass;
    pass.debug_name = name;
    pass.render_target = target;
    pass.swapchain = target ? 0 : m_swapchain->get_handle();
    pass.width = m_swapchain->get_width();
    pass.height = m_swapchain->get_height();
    pass.clear_flags = RHIClearFlags::Color;
    pass.clear_color = {0.035f, 0.045f, 0.065f, 1.0f};
    return pass;
}

void RHISandbox::draw_triangle(RHICommandList& commands)
{
    commands.bind_pipeline(*m_triangle_pipeline);
    commands.draw(3);
}

void RHISandbox::build_graph()
{
    m_graph.clear();

    RHIRenderTargetDescriptor render_target_descriptor;
    render_target_descriptor.debug_name = "Sandbox graph color";
    render_target_descriptor.width = m_swapchain->get_width();
    render_target_descriptor.height = m_swapchain->get_height();
    render_target_descriptor.depth_type = RHIDepthAttachmentType::None;
    render_target_descriptor.color_attachments = { { .format = RHITextureFormat::RGBA8, .filter = RHIFilter::Linear } };
    const auto color = m_graph.create_render_target(render_target_descriptor);

    m_graph.add_pass("Draw offscreen", { { .resource = color, .state = RHIResourceState::RenderTarget, .mode = RHIGraphAccessMode::Write } },
[this, color](RHICommandList& commands, const RHIGraphContext& context)
    {
        commands.begin_render_pass(make_pass("Offscreen triangle", context.get(color)));
        draw_triangle(commands);
        commands.end_render_pass();
    });

    m_graph.add_pass("Composite to window", { { .resource = color, .state = RHIResourceState::ShaderRead, .mode = RHIGraphAccessMode::Read } },
    [this, color](RHICommandList& commands, const RHIGraphContext& context)
    {
        const auto attachment = m_backend.get_render_target_color_attachment(context.get(color), 0);
        RHIResourceBindings bindings;
        bindings.set_texture(0, attachment, RHITextureDimension::Texture2D);
        commands.begin_render_pass(make_pass("Composite"));
        commands.bind_pipeline(*m_texture_pipeline);
        commands.bind_resources(bindings);
        commands.draw(3);
        commands.end_render_pass();
    });

    m_graph.compile();
}

void RHISandbox::update()
{
    int width = 0, height = 0;
    Window::get_framebuffer_size(width, height);
    m_drawable = width > 0 && height > 0;

    if (!m_drawable)
    {
        this_thread::sleep_for(chrono::milliseconds(16));
        return;
    }

    const auto w = static_cast<uint32_t>(width);
    const auto h = static_cast<uint32_t>(height);

    if (w != m_swapchain->get_width() || h != m_swapchain->get_height())
    {
        m_swapchain->resize(w, h);
        if (m_demo == RHISandboxDemo::RenderGraph)
        {
            build_graph();
        }
    }
}

void RHISandbox::render()
{
    if (!m_drawable)
    {
        return;
    }

    RenderDocManager::begin_frame();
    m_swapchain->acquire_next_image();
    m_commands.begin();

    if (m_demo == RHISandboxDemo::RenderGraph)
    {
        m_graph.execute(m_commands);
    }
    else
    {
        m_commands.begin_render_pass(make_pass("Sandbox back buffer"));
        if (m_demo == RHISandboxDemo::Triangle)
        {
            draw_triangle(m_commands);
        }
        else
        {
            m_commands.bind_pipeline(*m_texture_pipeline);
            m_commands.bind_vertex_buffer(0, m_vertices->get_handle());
            m_commands.bind_index_buffer(m_indices->get_handle());
            m_commands.bind_resources(*m_quad_bindings);
            m_commands.draw_indexed(RHIIndexType::UInt16, 6);
        }
        m_commands.end_render_pass();
    }

    m_commands.end();
    RenderDocManager::end_frame();
    m_swapchain->present();
}

void RHISandbox::destroy_resources()
{
    m_graph.clear();
    m_quad_bindings.reset();
    m_descriptor_cache.clear();
    m_sampler.reset();
    m_texture.reset();
    m_indices.reset();
    m_vertices.reset();
    m_triangle_pipeline.reset();
    m_texture_pipeline.reset();
    m_pipeline_cache.clear();
    m_swapchain.reset();
}

void RHISandbox::shutdown()
{
    if (!m_backend_initialized)
    {
        return;
    }

    if (m_commands.is_recording())
    {
        if (m_commands.is_inside_render_pass())
        {
            m_commands.end_render_pass();
        }
        m_commands.end();
    }

    destroy_resources();
    m_backend.shutdown();
    m_backend_initialized = false;
    m_drawable = false;
}

int run_rhi_sandbox()
{
    Logger::initialize();
    Logger::set_file_sink([](const string& message)
    {
        std::println(stderr, "{}", message);
    });

    const auto shutdown_logger = []()
    {
        Logger::shutdown();
        Logger::set_file_sink({});
    };

    string name = "triangle";
    CommandLine::get_value("-rhi-demo", name);
    RHISandboxDemo demo;
    if (name == "triangle")
    {
        demo = RHISandboxDemo::Triangle;
    }
    else if (name == "quad")
    {
        demo = RHISandboxDemo::TexturedQuad;
    }
    else if (name == "graph")
    {
        demo = RHISandboxDemo::RenderGraph;
    }
    else
    {
        B3D_LOG_ERROR("Unknown RHI demo '%s'. Use triangle, quad or graph.", name.c_str());
        shutdown_logger();
        return 1;
    }

    RenderDocManager::initialize();
    WindowDescriptor window;
    window.title = "Bak3D RHI Sandbox";

    if (!Window::initialize(window))
    {
        RenderDocManager::shutdown();
        shutdown_logger();
        return 1;
    }
    
    EventManager::initialize();
    RHISandbox sandbox(demo);

    int result = 0;
    try
    {
        if (!sandbox.initialize())
        {
            result = 1;
        }
        else
        {
            B3D_LOG_INFO("RHI sandbox running: %s. Press Escape to exit.", name.c_str());
            bool capture_key_down = false;
            while (!EventManager::is_exit_requested())
            {
                Window::poll_events();
                EventManager::begin_update();
                EventManager::update();

                if (EventManager::is_exit_requested())
                {
                    break;
                }

                const bool capture_pressed = Window::is_key_down(WindowKey::F12);
                if (capture_pressed && !capture_key_down)
                {
                    RenderDocManager::trigger_capture();
                }

                capture_key_down = capture_pressed;
                sandbox.update();
                sandbox.render();
            }
        }
    }
    catch (const exception& error)
    {
        B3D_LOG_ERROR("RHI sandbox failed: %s", error.what());
        result = 1;
    }
    sandbox.shutdown();
    EventManager::shutdown();
    Window::shutdown();
    RenderDocManager::shutdown();
    shutdown_logger();
    
    return result;
}
