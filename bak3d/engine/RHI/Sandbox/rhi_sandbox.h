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

#include "RHI/Backends/opengl_backend.h"
#include "RHI/Caches/descriptor_cache.h"
#include "RHI/Caches/pipeline_cache.h"
#include "RHI/Commands/command_list.h"
#include "RHI/Presentation/swapchain.h"
#include "RHI/Graph/render_graph.h"
#include "RHI/Resources/buffer.h"
#include "RHI/Resources/texture.h"
#include "RHI/Resources/sampler.h"
#include "RHI/Resources/resource_bindings.h"

using namespace RHI;

enum class RHISandboxDemo
{
    Triangle,
    TexturedQuad,
    RenderGraph
};

/**
 * Simple exposed RHI sandbox system for running the RHI standalone.
 * Used for quick testing and reproducing different RHI-specific bugs and exceptions in a simple environment.
 */
class RHISandbox
{
public:
    explicit RHISandbox(RHISandboxDemo demo = RHISandboxDemo::Triangle) : m_demo(demo) {}

    bool initialize();
    void shutdown();

    void update();
    void render();

private:
    void create_resources();
    void destroy_resources();
    void build_graph();
    void draw_triangle(RHICommandList& commands);
    RHIRenderPassDescriptor make_pass(const char* name, std::uint64_t target = 0) const;

    RHISandboxDemo m_demo;
    OpenGLBackend m_backend;
    bool m_backend_initialized = false;
    bool m_drawable = false;

    std::unique_ptr<RHISwapchain> m_swapchain;

    RHIPipelineCache m_pipeline_cache;
    RHIDescriptorCache m_descriptor_cache;
    std::shared_ptr<RHIPipeline> m_triangle_pipeline;
    std::shared_ptr<RHIPipeline> m_texture_pipeline;
    std::shared_ptr<const RHIResourceBindings> m_quad_bindings;
    std::unique_ptr<VertexBuffer> m_vertices;
    std::unique_ptr<ElementBuffer> m_indices;
    std::unique_ptr<RHITexture> m_texture;
    std::unique_ptr<RHISampler> m_sampler;
    RHIRenderGraph m_graph;
    
    RHICommandList m_commands;
};

// Runs only the platform, input and RHI services. Returns a process exit code.
int run_rhi_sandbox();
