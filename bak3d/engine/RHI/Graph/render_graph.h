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

#include <functional>
#include <string>
#include <vector>

#include "RHI/Commands/command_list.h"

namespace RHI
{
    struct RHIGraphResource
    {
        std::size_t index; // Handle of resource (in a struct for easier readability)
    };

    struct RHIGraphPass
    {
        std::size_t index;
    };

    enum class RHIGraphAccessMode
    {
        Read, // A pass consumes existing resources (ex: Lighting reads GBuffer)
        Write, // A pass produces new resources (ex: Geometry writes on GBuffer)
        ReadWrite // A pass reads and modifies the same resource (ex: A compute simulation reads particle positions and updates them on the same pass)
    };

    struct RHIGraphAccess
    {
        RHIGraphResource resource;
        RHIResourceState state;
        RHIGraphAccessMode mode = RHIGraphAccessMode::Read;
    };

    class RHIGraphContext
    {
    public:
        std::uint64_t get(RHIGraphResource resource) const;

    private:
        friend class RHIRenderGraph;

        RHIGraphContext(const std::vector<std::uint64_t>& handles, const std::vector<RHIGraphAccess>& accesses)
            : m_handles(handles), m_accesses(accesses) {}

        const std::vector<std::uint64_t>& m_handles;
        const std::vector<RHIGraphAccess>& m_accesses;
    };

    /**
     * Represent the relationships between render passes.
     * Import resources in a graph and manage their connection and lifetime.
     * Check their access mode (Read, Write, ReadWrite) and trace their depencencies before all passes get executed.
     * Optimize the lifetime of a resource so it doesn't get removed too late or too early.
     * - Ex: Pass A writes Texture X, Pass B reads Texture X, therefore, Pass B depends on A.
     * - Ex: A GBuffer is only used for Base Geometry up until Lighting pass,
     *       and then it's no longer needed. So the Graph retires it early instead of keeping it active until the end.
     *
     * The Graph only computes the first and last use in order to allocate its lifetime.
     */
    class RHIRenderGraph
    {
    public:
        using Execute = std::function<void(RHICommandList&, const RHIGraphContext&)>;

        RHIGraphResource import_resource(RHIResourceKind kind, std::uint64_t handle, RHIResourceState initial_state);
        RHIGraphResource import_render_target(std::uint64_t handle, RHIResourceState initial_state);

        RHIGraphResource create_buffer(RHIBufferTarget target, std::size_t size, RHIBufferUsage usage);
        RHIGraphResource create_texture(const RHITextureDescriptor& descriptor);
        RHIGraphResource create_render_target(const RHIRenderTargetDescriptor& descriptor);

        RHIGraphPass add_pass(std::string name, std::vector<RHIGraphAccess> accesses, Execute execute);
        void add_dependency(RHIGraphPass before, RHIGraphPass after);

        void compile();
        void execute(RHICommandList& commands);
        void clear();

    private:
        enum class GraphResourceType
        {
            Buffer,
            Texture,
            RenderTarget
        };

        struct GraphResource
        {
            GraphResourceType type = GraphResourceType::Buffer;
            bool imported = false;
            std::uint64_t handle = 0;
            RHIResourceState initial = RHIResourceState::Undefined;
            RHIBufferTarget target = RHIBufferTarget::Storage;
            std::size_t size = 0;
            RHIBufferUsage usage = RHIBufferUsage::Static;
            RHITextureDescriptor texture;
            RHIRenderTargetDescriptor render_target;
        };

        struct GraphPass
        {
            std::string name;
            std::vector<RHIGraphAccess> accesses;
            Execute execute;
        };

        std::vector<GraphResource> m_resources;
        std::vector<GraphPass> m_passes;
        std::vector<std::pair<std::size_t, std::size_t>> m_dependencies;
        std::vector<std::size_t> m_order, m_first, m_last;

        bool m_compiled = false;
    };
}
