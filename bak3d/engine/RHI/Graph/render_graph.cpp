#include "render_graph.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <set>
#include <stdexcept>
#include <utility>

namespace RHI
{
    std::uint64_t RHIGraphContext::get(const RHIGraphResource resource) const
    {
        if (resource.index >= m_handles.size() || !m_handles[resource.index]
            || !std::ranges::any_of(m_accesses, [&](const auto& a) { return a.resource.index == resource.index; }))
            throw std::logic_error("Graph resource is unavailable or undeclared in this pass.");
        return m_handles[resource.index];
    }

    RHIGraphResource RHIRenderGraph::import_resource(const RHIResourceKind kind, const std::uint64_t handle, const RHIResourceState initial)
    {
        if (!handle) throw std::invalid_argument("Cannot import a null resource.");
        GraphResource r;
        r.type = kind == RHIResourceKind::Buffer ? GraphResourceType::Buffer : GraphResourceType::Texture;
        for (const auto& existing : m_resources)
            if (existing.imported && existing.type == r.type && existing.handle == handle)
                throw std::invalid_argument("The same resource cannot be imported twice.");
        r.imported = true; r.handle = handle; r.initial = initial;
        m_resources.push_back(std::move(r)); m_compiled = false;
        return { m_resources.size() - 1 };
    }

    RHIGraphResource RHIRenderGraph::import_render_target(const std::uint64_t handle, const RHIResourceState initial)
    {
        if (!handle) throw std::invalid_argument("Cannot import a null render target.");
        GraphResource r;
        r.type = GraphResourceType::RenderTarget; r.imported = true; r.handle = handle; r.initial = initial;
        for (const auto& existing : m_resources)
            if (existing.imported && existing.type == r.type && existing.handle == handle)
                throw std::invalid_argument("The same render target cannot be imported twice.");
        m_resources.push_back(std::move(r)); m_compiled = false;
        return { m_resources.size() - 1 };
    }

    RHIGraphResource RHIRenderGraph::create_buffer(const RHIBufferTarget target, const std::size_t size, const RHIBufferUsage usage)
    {
        if (!size) throw std::invalid_argument("Graph buffer size must be nonzero.");
        GraphResource r;
        r.type = GraphResourceType::Buffer; r.target = target; r.size = size; r.usage = usage;
        m_resources.push_back(std::move(r)); m_compiled = false;
        return { m_resources.size() - 1 };
    }

    RHIGraphResource RHIRenderGraph::create_texture(const RHITextureDescriptor& descriptor)
    {
        if (descriptor.dimension != RHITextureDimension::Texture2D || !descriptor.width || !descriptor.height)
            throw std::invalid_argument("Graph transient textures currently require nonzero 2D dimensions.");
        GraphResource r;
        r.type = GraphResourceType::Texture; r.texture = descriptor;
        r.texture.debug_name = nullptr; r.texture.data = nullptr; r.texture.data_size = 0;
        for (auto& face : r.texture.cube_faces) face = nullptr;
        m_resources.push_back(std::move(r)); m_compiled = false;
        return { m_resources.size() - 1 };
    }

    RHIGraphResource RHIRenderGraph::create_render_target(const RHIRenderTargetDescriptor& descriptor)
    {
        if (descriptor.depth_type == RHIDepthAttachmentType::SharedTexture)
            throw std::invalid_argument("Transient render targets cannot borrow external depth.");
        GraphResource r;
        r.type = GraphResourceType::RenderTarget; r.render_target = descriptor;
        m_resources.push_back(std::move(r)); m_compiled = false;
        return { m_resources.size() - 1 };
    }

    RHIGraphPass RHIRenderGraph::add_pass(std::string name, std::vector<RHIGraphAccess> accesses, Execute execute)
    {
        if (!execute) throw std::invalid_argument("Graph pass needs an execution callback.");
        m_passes.push_back({ std::move(name), std::move(accesses), std::move(execute) });
        m_compiled = false;
        return { m_passes.size() - 1 };
    }

    void RHIRenderGraph::add_dependency(const RHIGraphPass before, const RHIGraphPass after)
    {
        if (before.index >= m_passes.size() || after.index >= m_passes.size() || before.index == after.index)
            throw std::invalid_argument("Invalid graph dependency.");
        m_dependencies.emplace_back(before.index, after.index); m_compiled = false;
    }

    void RHIRenderGraph::compile()
    {
        m_compiled = false;
        const auto none = (std::numeric_limits<std::size_t>::max)();
        std::vector<std::size_t> writer(m_resources.size(), none);
        std::vector<std::set<std::size_t>> readers(m_resources.size()), edges(m_passes.size());
        auto edge = [&](std::size_t a, std::size_t b) { if (a != none && a != b) edges[a].insert(b); };
        for (std::size_t p = 0; p < m_passes.size(); ++p)
        {
            std::set<std::size_t> seen;
            for (const auto& access : m_passes[p].accesses)
            {
                const auto r = access.resource.index;
                if (r >= m_resources.size() || !seen.insert(r).second || access.state == RHIResourceState::Undefined)
                    throw std::invalid_argument("Invalid or duplicate resource access in graph pass.");
                const bool buffer = m_resources[r].type == GraphResourceType::Buffer;
                const bool buffer_only = access.state == RHIResourceState::IndirectArgument
                    || access.state == RHIResourceState::VertexBuffer || access.state == RHIResourceState::IndexBuffer;
                const bool image_only = access.state == RHIResourceState::RenderTarget
                    || access.state == RHIResourceState::DepthWrite || access.state == RHIResourceState::Present;
                if ((buffer && image_only) || (!buffer && buffer_only))
                    throw std::invalid_argument("Graph resource state is incompatible with its type.");
                const bool writes = access.mode != RHIGraphAccessMode::Read;
                const bool reads = access.mode != RHIGraphAccessMode::Write;
                const bool write_state = access.state == RHIResourceState::RenderTarget || access.state == RHIResourceState::DepthWrite
                    || access.state == RHIResourceState::StorageWrite || access.state == RHIResourceState::CopyDestination;
                if (writes != write_state || (access.mode == RHIGraphAccessMode::ReadWrite && access.state != RHIResourceState::StorageWrite))
                    throw std::invalid_argument("Graph access mode and resource state disagree.");
                if (reads && writer[r] == none && (!m_resources[r].imported || m_resources[r].initial == RHIResourceState::Undefined))
                    throw std::logic_error("Graph reads a resource before it is initialized.");
                edge(writer[r], p);
                if (writes)
                {
                    for (auto reader : readers[r]) edge(reader, p);
                    readers[r].clear(); writer[r] = p;
                }
                else readers[r].insert(p);
            }
        }
        for (const auto& [a, b] : m_dependencies) edge(a, b);
        std::vector<std::size_t> degree(m_passes.size(), 0);
        for (const auto& list : edges) for (auto b : list) ++degree[b];
        std::priority_queue<std::size_t, std::vector<std::size_t>, std::greater<>> ready;
        for (std::size_t i = 0; i < degree.size(); ++i) if (!degree[i]) ready.push(i);
        m_order.clear();
        while (!ready.empty())
        {
            const auto p = ready.top(); ready.pop(); m_order.push_back(p);
            for (auto next : edges[p]) if (--degree[next] == 0) ready.push(next);
        }
        if (m_order.size() != m_passes.size()) throw std::logic_error("Render graph contains a dependency cycle.");
        m_first.assign(m_resources.size(), none); m_last.assign(m_resources.size(), none);
        for (std::size_t i = 0; i < m_order.size(); ++i)
        {
            for (const auto& a : m_passes[m_order[i]].accesses)
            {
                const auto r = a.resource.index;
                if (m_first[r] == none) m_first[r] = i;
                m_last[r] = i;
            }
        }
        m_compiled = true;
    }

    void RHIRenderGraph::execute(RHICommandList& commands)
    {
        if (!commands.is_recording() || commands.is_inside_render_pass())
            throw std::logic_error("Execute the graph on an active list outside a render pass.");
        if (!m_compiled) compile();
        auto& backend = RHIBackend::active();
        std::vector<std::uint64_t> handles(m_resources.size(), 0);
        std::vector<RHIResourceState> states;
        for (const auto& r : m_resources) states.push_back(r.initial);
        auto retire = [&](std::size_t i)
        {
            if (!handles[i] || m_resources[i].imported) return;
            const auto type = m_resources[i].type == GraphResourceType::Buffer ? RHIRetiredResourceType::Buffer
                : m_resources[i].type == GraphResourceType::Texture ? RHIRetiredResourceType::Texture : RHIRetiredResourceType::RenderTarget;
            backend.retire_resource(type, handles[i]); handles[i] = 0;
        };
        for (std::size_t i = 0; i < m_resources.size(); ++i) if (m_resources[i].imported) handles[i] = m_resources[i].handle;
        try
        {
            for (std::size_t step = 0; step < m_order.size(); ++step)
            {
                auto& pass = m_passes[m_order[step]];
                for (const auto& access : pass.accesses)
                {
                    const auto i = access.resource.index;
                    auto& r = m_resources[i];
                    if (!r.imported && m_first[i] == step)
                    {
                        if (r.type == GraphResourceType::Buffer) handles[i] = backend.create_buffer(r.target, r.size, nullptr, r.usage, "Graph buffer");
                        else if (r.type == GraphResourceType::Texture) handles[i] = backend.create_texture(r.texture);
                        else handles[i] = backend.create_render_target(r.render_target);
                        if (!handles[i]) throw std::runtime_error("Graph resource allocation failed.");
                    }
                    const auto kind = r.type == GraphResourceType::Buffer ? RHIResourceKind::Buffer : RHIResourceKind::Texture;
                    commands.transition_resource(handles[i], kind, states[i], access.state);
                    states[i] = access.state;
                    if (r.imported) r.initial = access.state;
                }
                pass.execute(commands, RHIGraphContext(handles, pass.accesses));
                if (commands.is_inside_render_pass()) throw std::logic_error("Graph callback left a render pass open.");
                for (const auto& access : pass.accesses)
                    if (m_last[access.resource.index] == step) retire(access.resource.index);
            }
        }
        catch (...)
        {
            if (commands.is_inside_render_pass()) commands.end_render_pass();
            for (std::size_t i = 0; i < handles.size(); ++i) retire(i);
            throw;
        }
    }

    void RHIRenderGraph::clear()
    {
        m_resources.clear(); m_passes.clear(); m_dependencies.clear();
        m_order.clear(); m_first.clear(); m_last.clear(); m_compiled = false;
    }
}
