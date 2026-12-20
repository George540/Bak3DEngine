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

#include <cstdint>
#include <vector>

#include "RHI/Backends/rhi_backend.h"

namespace RHI
{
    class RHIPipeline;
    class RHIResourceBindings;

    /**
     * Backend-neutral command interface.
     * NOTE: The OpenGL backend executes each call immediately.
     * @TODO: IMPORTANT! Make a command buffer for more modern graphics APIs
     * */
    class RHICommandList
    {
    public:
        void begin();
        void end();

        void begin_render_pass(const RHIRenderPassDescriptor& render_pass_descriptor);
        void end_render_pass();

        void set_viewport(const RHIViewport& viewport);
        void set_scissor(const RHIScissor& scissor);

        void bind_pipeline(const RHIPipeline& pipeline);
        // Call after external graphics API commands. Rebind the pipeline and resources afterward.
        void invalidate_bindings();
        void bind_vertex_buffer(std::uint32_t binding, std::uint64_t vertex_buffer, std::size_t offset = 0);
        void bind_index_buffer(std::uint64_t index_buffer);
        void bind_resources(const RHIResourceBindings& bindings);

        void draw(std::uint32_t vertex_count, std::uint32_t first_vertex = 0, std::uint32_t instance_count = 1);
        void draw_indexed(RHIIndexType index_type, std::uint32_t index_count, std::uint32_t first_index = 0, std::int32_t base_vertex = 0, std::uint32_t instance_count = 1);
        void draw_indirect(std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type = RHIIndexType::UInt32, std::uint64_t byte_offset = 0);
        void draw_multi_indirect(std::uint64_t argument_buffer, bool indexed, std::uint32_t draw_count, std::uint32_t stride = 0, RHIIndexType index_type = RHIIndexType::UInt32);

        void dispatch(std::uint32_t groups_x, std::uint32_t groups_y = 1, std::uint32_t groups_z = 1);
        void dispatch_indirect(std::uint64_t argument_buffer, std::uint64_t byte_offset = 0);

        void copy_buffer(std::uint64_t source, std::uint64_t destination, std::uint64_t source_offset, std::uint64_t destination_offset, std::uint64_t size);
        void copy_texture(std::uint64_t source, std::uint64_t destination, RHITextureDimension dimension, std::uint32_t width, std::uint32_t height);
        void transition_resource(std::uint64_t handle, RHIResourceKind kind, RHIResourceState before, RHIResourceState after);

        bool is_recording() const { return m_recording; }
        bool is_inside_render_pass() const { return m_inside_render_pass; }

    private:
        void require_recording() const;
        void require_draw_pipeline() const;
        void require_shader_resources() const;
        void require_vertex_input(bool indexed) const;

        bool m_recording = false;
        bool m_inside_render_pass = false;
        const RHIPipeline* m_pipeline = nullptr;
        std::vector<std::uint32_t> m_vertex_bindings;
        bool m_index_bound = false;
        bool m_resources_bound = false;
    };
}
