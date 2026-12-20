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

#include "sampler.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RHISampler::RHISampler(const RHISamplerDescriptor& sampler_descriptor, const char* debug_name) :
        m_handle(RHIBackend::active().create_sampler(sampler_descriptor, debug_name))
    {
        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create sampler.");
        }
    }

    RHISampler::RHISampler(RHISampler&& other) noexcept :
        m_handle(std::exchange(other.m_handle, 0))
    {
        
    }

    RHISampler::~RHISampler()
    {
        reset();
    }

    RHISampler& RHISampler::operator=(RHISampler&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_handle = std::exchange(other.m_handle, 0);
        }
        return *this;
    }

    void RHISampler::bind(const std::uint32_t slot) const
    {
        RHIBackend::active().bind_sampler(m_handle, slot);
    }

    void RHISampler::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().retire_resource(RHIRetiredResourceType::Sampler, m_handle);
            m_handle = 0;
        }
    }
}
