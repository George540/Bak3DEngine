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
#include <algorithm>
#include <utility>

namespace RHI
{
    RHIPipeline::RHIPipeline(const RHIPipelineDescriptor& pipeline_descriptor) :
        m_pipeline_descriptor(pipeline_descriptor)
    {
        auto& backend = RHIBackend::active();
        const auto& backend_capabilities = backend.get_capabilities();

        if ((pipeline_descriptor.type == RHIPipelineType::Compute && !backend_capabilities.compute)
            || (pipeline_descriptor.fill_mode == RHIFillMode::Wireframe && !backend_capabilities.wireframe)
            || (pipeline_descriptor.color_blend_attachments.size() > 1 && !backend_capabilities.independent_blend)
            || (pipeline_descriptor.reflect_bindings && !backend_capabilities.shader_reflection))
        {
            throw std::invalid_argument("Pipeline requests an unsupported device feature.");
        }

        m_handle = backend.create_pipeline(pipeline_descriptor);
        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create pipeline.");
        }

        if (m_pipeline_descriptor.reflect_bindings)
        {
            try
            {
                if (!backend_capabilities.shader_reflection)
                {
                    throw std::runtime_error("Shader reflection is unsupported.");
                }

                const auto reflected = RHIBackend::active().reflect_bindings(m_handle);

                auto matches = [](const auto& a, const auto& b) { return a.type == b.type && a.slot == b.slot; };

                for (const auto& declared : m_pipeline_descriptor.binding_layout)
                {
                    if (declared.required && !std::ranges::any_of(reflected, [&](const auto& r) { return matches(declared, r); }))
                    {
                        throw std::invalid_argument("Declared required binding was not found in the linked shader.");
                    }
                }
                for (const auto& binding : reflected)
                {
                    if (!std::ranges::any_of(m_pipeline_descriptor.binding_layout, [&](const auto& r) { return matches(binding, r); }))
                    {
                        m_pipeline_descriptor.binding_layout.push_back(binding);
                    }
                }
            }
            catch (...)
            {
                RHIBackend::active().destroy_pipeline(m_handle);
                m_handle = 0;
                throw;
            }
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
            RHIBackend::active().retire_resource(RHIRetiredResourceType::Pipeline, m_handle);
            m_handle = 0;
        }
    }
}
