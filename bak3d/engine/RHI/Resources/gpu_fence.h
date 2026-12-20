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

#include "RHI/Backends/rhi_backend.h"

namespace RHI
{
    /**
     * Ensure the CPU waits for the GPU to finish processing commands using a GPU fense.
     * Use time-outs for ensuring the CPU waits for the GPU to finish.
     * If GPU is done, signal CPU. If failed the timeout phase, 
     */
    class RHIGPUFence
    {
    public:
        RHIGPUFence();
        RHIGPUFence(const RHIGPUFence&) = delete;
        RHIGPUFence(RHIGPUFence&& other) noexcept;
        ~RHIGPUFence();

        RHIGPUFence& operator=(const RHIGPUFence&) = delete;
        RHIGPUFence& operator=(RHIGPUFence&& other) noexcept;

        RHIFenceStatus wait(std::uint64_t timeout_ns = 0) const;

    private:
        std::uint64_t m_handle = 0;
    };
}
