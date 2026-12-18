#include "command_list.h"

#include <stdexcept>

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

    void RHICommandList::begin()
    {
        if (m_recording)
        {
            throw std::logic_error("RHI command list is already active.");
        }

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
    }

    void RHICommandList::bind_resources(const RHIResourceBindings& bindings)
    {
        require_draw_pipeline();
        bindings.apply(*m_pipeline);
    }

    void RHICommandList::draw(const std::uint32_t vertex_count, const std::uint32_t first_vertex, const std::uint32_t instance_count)
    {
        require_draw_pipeline();

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Draw calls require an active render pass.");
        }

        RHIBackend::active().draw(m_pipeline->get_descriptor().topology, vertex_count, first_vertex, instance_count);
    }

    void RHICommandList::draw_indexed(const RHIIndexType index_type, const std::uint32_t index_count, const std::uint32_t first_index, const std::int32_t base_vertex, const std::uint32_t instance_count)
    {
        require_draw_pipeline();

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Indexed draw calls require an active render pass.");
        }

        RHIBackend::active().draw_indexed(m_pipeline->get_descriptor().topology, index_type, index_count, first_index, base_vertex, instance_count);
    }

    void RHICommandList::draw_indirect(const std::uint64_t argument_buffer, const bool indexed, const RHIIndexType index_type, const std::uint64_t byte_offset)
    {
        require_draw_pipeline();

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Indirect draw calls require an active render pass.");
        }

        RHIBackend::active().draw_indirect(m_pipeline->get_descriptor().topology, argument_buffer, indexed, index_type, byte_offset);
    }

    void RHICommandList::draw_multi_indirect(const std::uint64_t argument_buffer, const bool indexed, const std::uint32_t draw_count, const std::uint32_t stride, const RHIIndexType index_type)
    {
        require_draw_pipeline();

        if (!m_inside_render_pass)
        {
            throw std::logic_error("Multi-draw indirect calls require an active render pass.");
        }

        RHIBackend::active().draw_multi_indirect(m_pipeline->get_descriptor().topology, argument_buffer, indexed, index_type, draw_count, stride);
    }

    void RHICommandList::dispatch(const std::uint32_t groups_x, const std::uint32_t groups_y, const std::uint32_t groups_z)
    {
        require_draw_pipeline();

        if (m_pipeline->get_descriptor().type != RHIPipelineType::Compute)
        {
            throw std::logic_error("Compute dispatch requires a compute pipeline.");
        }

        RHIBackend::active().dispatch(groups_x, groups_y, groups_z);
    }

    void RHICommandList::dispatch_indirect(const std::uint64_t argument_buffer, const std::uint64_t byte_offset)
    {
        require_draw_pipeline();

        if (m_pipeline->get_descriptor().type != RHIPipelineType::Compute)
        {
            throw std::logic_error("Indirect compute dispatch requires a compute pipeline.");
        }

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
    if (before == after)
    {
        return;
    }
        
    RHIBackend::active().transition_resource(handle, kind, before, after);
}
}
