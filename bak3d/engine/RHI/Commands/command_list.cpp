#include "command_list.h"

#include <stdexcept>
#include <algorithm>

#include "RHI/Resources/pipeline.h"
#include "RHI/Resources/resource_bindings.h"

namespace RHI
{
    void RHICommandList::require_recording() const
    {
        if (!m_recording)
        {
            throw std::logic_error("RHI command list is not active. Call begin() first.");
        }
    }

    void RHICommandList::require_draw_pipeline() const
    {
        require_recording();

        if (!m_pipeline)
        {
            throw std::logic_error("Bind an RHI pipeline before issuing GPU work.");
        }
    }

    void RHICommandList::require_shader_resources() const
    {
        if (!m_resources_bound && m_pipeline)
        {
            for (const auto& requirement : m_pipeline->get_descriptor().binding_layout)
            {
                if (requirement.required)
                {
                    throw std::logic_error("Bind required shader resources before issuing GPU work.");
                }
            }
        }
    }

    void RHICommandList::require_vertex_input(const bool indexed) const
    {
        require_draw_pipeline();
        require_shader_resources();
        if (!m_inside_render_pass)
        {
            throw std::logic_error("Draw calls require an active render pass.");
        }
        for (const auto& attribute : m_pipeline->get_descriptor().vertex_input.attributes)
        {
            if (std::ranges::find(m_vertex_bindings, attribute.binding) == m_vertex_bindings.end())
            {
                throw std::logic_error("Bind every vertex input used by the pipeline before drawing.");
            }
        }
        if (indexed && !m_index_bound)
        {
            throw std::logic_error("Bind an index buffer before an indexed draw.");
        }
    }

    void RHICommandList::begin()
    {
        if (m_recording)
        {
            throw std::logic_error("RHI command list is already active.");
        }

        RHIBackend::active().invalidate_state_cache(); // Legacy GL may have changed state between lists.
        m_recording = true;
        m_inside_render_pass = false;
        m_pipeline = nullptr;
    }

    void RHICommandList::end()
    {
        require_recording();

        if (m_inside_render_pass)
        {
            throw std::logic_error("End the active render pass before ending the command list.");
        }

        m_recording = false;
        m_pipeline = nullptr;
        RHIBackend::active().collect_garbage(); // OpenGL commands have already been issued.
    }

    void RHICommandList::begin_render_pass(const RHIRenderPassDescriptor& render_pass_descriptor)
    {
        require_recording();

        if (m_inside_render_pass)
        {
            throw std::logic_error("Render passes cannot be nested.");
        }

        RHIBackend::active().begin_render_pass(render_pass_descriptor);
        m_inside_render_pass = true;
        m_pipeline = nullptr;
    }

    void RHICommandList::end_render_pass()
    {
        require_recording();

        if (!m_inside_render_pass)
        {
            throw std::logic_error("No render pass is active.");
        }

        RHIBackend::active().end_render_pass();
        m_inside_render_pass = false;
        m_pipeline = nullptr;
    }

    void RHICommandList::set_viewport(const RHIViewport& viewport)
    {
        require_recording();
        RHIBackend::active().set_viewport(viewport);
    }

    void RHICommandList::set_scissor(const RHIScissor& scissor)
    {
        require_recording();
        RHIBackend::active().set_scissor(scissor);
    }

    void RHICommandList::bind_pipeline(const RHIPipeline& pipeline)
    {
        require_recording();

        if (m_inside_render_pass && pipeline.get_descriptor().type != RHIPipelineType::Graphics)
        {
            throw std::logic_error("Compute pipelines cannot be bound inside a render pass.");
        }
        if (!m_inside_render_pass && pipeline.get_descriptor().type != RHIPipelineType::Compute)
        {
            throw std::logic_error("Graphics pipelines must be bound inside a render pass.");
        }

        pipeline.bind();
        m_pipeline = &pipeline;
        m_vertex_bindings.clear();
        m_index_bound = false;
        m_resources_bound = false;
    }

    void RHICommandList::invalidate_bindings()
    {
        require_recording();
        RHIBackend::active().invalidate_state_cache();
        m_pipeline = nullptr;
        m_vertex_bindings.clear();
        m_index_bound = false;
        m_resources_bound = false;
    }

    void RHICommandList::bind_vertex_buffer(const std::uint32_t binding, const std::uint64_t vertex_buffer, const std::size_t offset)
    {
        require_recording();

        if (!m_pipeline || !m_inside_render_pass || !vertex_buffer)
        {
            throw std::logic_error("Bind a graphics pipeline and a valid vertex buffer first.");
        }
        const auto& bindings = m_pipeline->get_descriptor().vertex_input.bindings;
        if (std::ranges::find(bindings, binding, &RHIVertexBinding::binding) == bindings.end())
        {
            throw std::invalid_argument("Vertex binding is not present in the pipeline layout.");
        }

        RHIBackend::active().bind_vertex_buffer(binding, vertex_buffer, offset);
        if (std::ranges::find(m_vertex_bindings, binding) == m_vertex_bindings.end())
        {
            m_vertex_bindings.push_back(binding);
        }
    }

    void RHICommandList::bind_index_buffer(const std::uint64_t index_buffer)
    {
        require_recording();

        if (!m_pipeline || !m_inside_render_pass || !index_buffer)
        {
            throw std::logic_error("Bind a graphics pipeline and a valid index buffer first.");
        }

        RHIBackend::active().bind_index_buffer(index_buffer);
        m_index_bound = true;
    }

    void RHICommandList::bind_resources(const RHIResourceBindings& bindings)
    {
        require_draw_pipeline();
        bindings.apply(*m_pipeline);
        m_resources_bound = true;
    }

    void RHICommandList::draw(const std::uint32_t vertex_count, const std::uint32_t first_vertex, const std::uint32_t instance_count)
    {
        require_vertex_input(false);

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Draw calls require an active render pass.");
        }

        RHIBackend::active().draw(m_pipeline->get_descriptor().topology, vertex_count, first_vertex, instance_count);
    }

    void RHICommandList::draw_indexed(const RHIIndexType index_type, const std::uint32_t index_count, const std::uint32_t first_index, const std::int32_t base_vertex, const std::uint32_t instance_count)
    {
        require_vertex_input(true);

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Indexed draw calls require an active render pass.");
        }

        RHIBackend::active().draw_indexed(m_pipeline->get_descriptor().topology, index_type, index_count, first_index, base_vertex, instance_count);
    }

    void RHICommandList::draw_indirect(const std::uint64_t argument_buffer, const bool indexed, const RHIIndexType index_type, const std::uint64_t byte_offset)
    {
        require_vertex_input(indexed);

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Indirect draw calls require an active render pass.");
        }

        RHIBackend::active().draw_indirect(m_pipeline->get_descriptor().topology, argument_buffer, indexed, index_type, byte_offset);
    }

    void RHICommandList::draw_multi_indirect(const std::uint64_t argument_buffer, const bool indexed, const std::uint32_t draw_count, const std::uint32_t stride, const RHIIndexType index_type)
    {
        require_vertex_input(indexed);

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Multi-draw indirect calls require an active render pass.");
        }

        RHIBackend::active().draw_multi_indirect(m_pipeline->get_descriptor().topology, argument_buffer, indexed, index_type, draw_count, stride);
    }

    void RHICommandList::dispatch(const std::uint32_t groups_x, const std::uint32_t groups_y, const std::uint32_t groups_z)
    {
        require_draw_pipeline();
        require_shader_resources();

        if (m_pipeline->get_descriptor().type != RHIPipelineType::Compute)
        {
            throw std::logic_error("Compute dispatch requires a compute pipeline.");
        }

        const auto& caps = RHIBackend::active().get_capabilities();
        if (!caps.compute
            || groups_x > static_cast<std::uint32_t>(caps.max_compute_work_group_count[0])
            || groups_y > static_cast<std::uint32_t>(caps.max_compute_work_group_count[1])
            || groups_z > static_cast<std::uint32_t>(caps.max_compute_work_group_count[2]))
            throw std::invalid_argument("Compute dispatch exceeds device capabilities.");
        RHIBackend::active().dispatch(groups_x, groups_y, groups_z);
    }

    void RHICommandList::dispatch_indirect(const std::uint64_t argument_buffer, const std::uint64_t byte_offset)
    {
        require_draw_pipeline();
        require_shader_resources();

        if (m_pipeline->get_descriptor().type != RHIPipelineType::Compute)
        {
            throw std::logic_error("Indirect compute dispatch requires a compute pipeline.");
        }

        if (!RHIBackend::active().get_capabilities().compute || !argument_buffer || byte_offset % 4 != 0)
            throw std::invalid_argument("Invalid indirect compute dispatch.");
        RHIBackend::active().dispatch_indirect(argument_buffer, byte_offset);
    }

    void RHICommandList::copy_buffer(const std::uint64_t source, const std::uint64_t destination, const std::uint64_t source_offset, const std::uint64_t destination_offset, const std::uint64_t size)
    {
        require_recording();

        if (m_inside_render_pass)
        {
            throw std::logic_error("Buffer copies cannot run inside a render pass.");
        }

        RHIBackend::active().copy_buffer(source, destination, source_offset, destination_offset, size);
    }

    void RHICommandList::copy_texture(const std::uint64_t source, const std::uint64_t destination, const RHITextureDimension dimension, const std::uint32_t width, const std::uint32_t height)
    {
        require_recording();

        if (m_inside_render_pass)
        {
            throw std::logic_error("Texture copies cannot run inside a render pass.");
        }

        RHIBackend::active().copy_texture(source, destination, dimension, width, height);
    }

void RHICommandList::transition_resource(const std::uint64_t handle, const RHIResourceKind kind, const RHIResourceState before, const RHIResourceState after)
{
    require_recording();

    if (m_inside_render_pass)
    {
        throw std::logic_error("Resource transitions cannot run inside a render pass.");
    }
    if (handle == 0)
    {
        throw std::invalid_argument("Cannot transition a null resource handle.");
    }
    if (before == after && before != RHIResourceState::StorageWrite)
    {
        return;
    }
        
    RHIBackend::active().transition_resource(handle, kind, before, after);
}
}
