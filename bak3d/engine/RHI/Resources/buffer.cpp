#include "buffer.h"

#include <stdexcept>

namespace RHI
{
    Buffer::Buffer(const RHIBufferTarget target, const std::size_t size, const void* data, const RHIBufferUsage usage, const char* debug_name) :
        m_target(target),
        m_size(size),
        m_usage(usage),
        m_handle(RHIBackend::active().create_buffer(target, size, data, usage, debug_name))
    {
    }

    Buffer::~Buffer()
    {
        if (m_handle != 0)
        {
            RHIBackend::active().retire_resource(RHIRetiredResourceType::Buffer, m_handle);
        }
    }

    void Buffer::bind() const
    {
        RHIBackend::active().bind_buffer(m_handle, m_target);
    }

    void Buffer::unbind() const
    {
        RHIBackend::active().unbind_buffer(m_target);
    }

    void Buffer::bind_buffer_data(const void* data, const std::size_t size)
    {
        RHIBackend::active().replace_buffer(m_handle, m_target, size, data, m_usage);
        m_size = size;
    }

    void Buffer::bind_buffer_sub_data(const void* data, const std::size_t size, const std::size_t offset)
    {
        if (offset > m_size || size > m_size - offset)
        {
            throw std::runtime_error("Buffer update exceeds allocated size.");
        }
        RHIBackend::active().update_buffer(m_handle, m_target, offset, size, data);
    }

    void Buffer::insert_memory_barrier(const RHIBarrier barrier)
    {
        RHIBackend::active().insert_barrier(barrier);
    }
}
