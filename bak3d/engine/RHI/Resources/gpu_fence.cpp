#include "gpu_fence.h"

#include <utility>

namespace RHI
{
    RHIGPUFence::RHIGPUFence()
    {
        auto& backend = RHIBackend::active();
        if (!backend.get_capabilities().gpu_fences || !(m_handle = backend.create_fence()))
        {
            throw std::runtime_error("Unable to create a GPU fence.");
        }
    }

    RHIGPUFence::RHIGPUFence(RHIGPUFence&& other) noexcept : m_handle(std::exchange(other.m_handle, 0))
    {
    }

    RHIGPUFence::~RHIGPUFence()
    {
        if (m_handle)
        {
            RHIBackend::active().destroy_fence(m_handle);
        }
    }

    RHIGPUFence& RHIGPUFence::operator=(RHIGPUFence&& other) noexcept
    {
        if (this != &other)
        {
            if (m_handle)
            {
                RHIBackend::active().destroy_fence(m_handle);
            }
            m_handle = std::exchange(other.m_handle, 0);
        }
        return *this;
    }

    RHIFenceStatus RHIGPUFence::wait(const std::uint64_t timeout_ns) const
    {
        return m_handle ? RHIBackend::active().wait_fence(m_handle, timeout_ns) : RHIFenceStatus::Failed;
    }
}
