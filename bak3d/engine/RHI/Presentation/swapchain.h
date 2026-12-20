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
     * Owns presentation state for a native surface.
     * NOTE: OpenGL backs this with the default framebuffer.
     */
    class RHISwapchain
    {
    public:
        explicit RHISwapchain(const RHISwapchainDescriptor& swapchain_descriptor);
        RHISwapchain(const RHISwapchain&) = delete;
        RHISwapchain(RHISwapchain&& other) noexcept;
        ~RHISwapchain();

        RHISwapchain& operator=(const RHISwapchain&) = delete;
        RHISwapchain& operator=(RHISwapchain&& other) noexcept;

        void resize(std::uint32_t width, std::uint32_t height);
        void set_present_mode(RHIPresentMode mode);
        std::uint32_t acquire_next_image();
        void present();

        std::uint64_t get_handle() const { return m_handle; }
        std::uint32_t get_width() const { return m_descriptor.width; }
        std::uint32_t get_height() const { return m_descriptor.height; }
        const RHISwapchainDescriptor& get_descriptor() const { return m_descriptor; }

    private:
        void reset();

        RHISwapchainDescriptor m_descriptor;
        std::uint64_t m_handle = 0;
        bool m_has_acquired_image = false;
    };
}
