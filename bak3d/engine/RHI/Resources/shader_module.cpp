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

#include "shader_module.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RHIShaderModule::RHIShaderModule(const RHIShaderStage stage, const char* source, const char* debug_name) :
        m_stage(stage),
        m_handle(RHIBackend::active().create_shader_module(stage, source, debug_name))
    {
        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create shader module.");
        }
    }

    RHIShaderModule::RHIShaderModule(RHIShaderModule&& other) noexcept :
        m_handle(std::exchange(other.m_handle, 0)),
        m_stage(other.m_stage)
    {
    }

    RHIShaderModule::~RHIShaderModule()
    {
        reset();
    }

    RHIShaderModule& RHIShaderModule::operator=(RHIShaderModule&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_handle = std::exchange(other.m_handle, 0);
            m_stage = other.m_stage;
        }
        return *this;
    }
        
    void RHIShaderModule::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().retire_resource(RHIRetiredResourceType::ShaderModule, m_handle);
            m_handle = 0;
        }
    }
}
