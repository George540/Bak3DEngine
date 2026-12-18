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

#include "pipeline.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RHIPipeline::RHIPipeline(const RHIPipelineDescriptor& pipeline_descriptor) :
        m_pipeline_descriptor(pipeline_descriptor),
        m_handle(RHIBackend::active().create_pipeline(pipeline_descriptor))
    {
        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create pipeline.");
        }
    }

    RHIPipeline::RHIPipeline(RHIPipeline&& other) noexcept :
        m_pipeline_descriptor(other.m_pipeline_descriptor),
        m_handle(std::exchange(other.m_handle, 0))
    {
    }

    RHIPipeline::~RHIPipeline()
    {
        reset();
    }

    RHIPipeline& RHIPipeline::operator=(RHIPipeline&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_pipeline_descriptor = other.m_pipeline_descriptor;
            m_handle = std::exchange(other.m_handle, 0);
        }
        return *this;
    }

    void RHIPipeline::bind() const
    {
        RHIBackend::active().bind_pipeline(m_handle, m_pipeline_descriptor);
    }

    void RHIPipeline::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().destroy_pipeline(m_handle);
            m_handle = 0;
        }
    }
}
