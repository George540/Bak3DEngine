#include "rhi_backend.h"

#include <utility>

void RHIBackend::retire_resource(const RHIRetiredResourceType type, const std::uint64_t handle)
{
    if (!handle) return;
    m_pending_retirements.push_back({ type, handle });
    ++m_resource_epoch;
}

void RHIBackend::destroy_retired(const RetiredResource& resource)
{
    switch (resource.type)
    {
    case RHIRetiredResourceType::Buffer: destroy_buffer(resource.handle); break;
    case RHIRetiredResourceType::Texture: destroy_texture(resource.handle); break;
    case RHIRetiredResourceType::Sampler: destroy_sampler(resource.handle); break;
    case RHIRetiredResourceType::ShaderModule: destroy_shader_module(resource.handle); break;
    case RHIRetiredResourceType::Pipeline: destroy_pipeline(resource.handle); break;
    case RHIRetiredResourceType::RenderTarget: destroy_render_target(resource.handle); break;
    }
}

void RHIBackend::collect_garbage()
{
    if (!m_pending_retirements.empty())
    {
        const auto fence = create_fence();
        if (fence)
        {
            m_retirement_batches.push_back({ fence, std::move(m_pending_retirements) });
            m_pending_retirements.clear();
        }
    }
    for (auto it = m_retirement_batches.begin(); it != m_retirement_batches.end();)
    {
        if (wait_fence(it->fence, 0) != RHIFenceStatus::Signaled)
        {
            ++it;
            continue;
        }
        for (const auto& resource : it->resources) destroy_retired(resource);
        destroy_fence(it->fence);
        it = m_retirement_batches.erase(it);
    }
}

void RHIBackend::drain_garbage()
{
    if (m_pending_retirements.empty() && m_retirement_batches.empty()) return;
    wait_idle();
    for (const auto& batch : m_retirement_batches)
    {
        for (const auto& resource : batch.resources) destroy_retired(resource);
        destroy_fence(batch.fence);
    }
    for (const auto& resource : m_pending_retirements) destroy_retired(resource);
    m_retirement_batches.clear();
    m_pending_retirements.clear();
}
