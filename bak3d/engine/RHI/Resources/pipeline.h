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

#pragma once

#include <cstdint>

#include "RHI/Backends/rhi_backend.h"

namespace RHI
{
    /**
     * Pipeline that combines shader modules with pipeline states.
     */
    class RHIPipeline
    {
    public:
        explicit RHIPipeline(const RHIPipelineDescriptor& pipeline_descriptor);
        RHIPipeline(const RHIPipeline&) = delete;
        RHIPipeline(RHIPipeline&& other) noexcept;
        ~RHIPipeline();

        RHIPipeline& operator=(const RHIPipeline&) = delete;
        RHIPipeline& operator=(RHIPipeline&& other) noexcept;

        void bind() const;

        std::uint64_t get_handle() const { return m_handle; }
        const RHIPipelineDescriptor& get_descriptor() const { return m_pipeline_descriptor; }

    private:
        void reset();

        RHIPipelineDescriptor m_pipeline_descriptor;
        std::uint64_t m_handle = 0;
    };
}
