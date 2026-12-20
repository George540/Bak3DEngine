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

#include "swapchain.h"

#include <stdexcept>
#include <utility>

namespace RHI
{
    RHISwapchain::RHISwapchain(const RHISwapchainDescriptor& swapchain_descriptor) : m_descriptor(swapchain_descriptor)
    {
        if (swapchain_descriptor.width == 0 || swapchain_descriptor.height == 0 || swapchain_descriptor.image_count == 0)
        {
            throw std::invalid_argument("Swapchain dimensions and image count must be non-zero.");
        }

        m_handle = RHIBackend::active().create_swapchain(swapchain_descriptor);

        if (!m_handle)
        {
            throw std::runtime_error("Backend failed to create swapchain.");
        }
    }

    RHISwapchain::RHISwapchain(RHISwapchain&& other) noexcept :
        m_descriptor(std::move(other.m_descriptor)),
        m_handle(std::exchange(other.m_handle, 0)),
        m_has_acquired_image(std::exchange(other.m_has_acquired_image, false))
    {
    }

    RHISwapchain::~RHISwapchain()
    {
        reset();
    }

    RHISwapchain& RHISwapchain::operator=(RHISwapchain&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_descriptor = std::move(other.m_descriptor);
            m_handle = std::exchange(other.m_handle, 0);
            m_has_acquired_image = std::exchange(other.m_has_acquired_image, false);
        }
        return *this;
    }

    void RHISwapchain::resize(const std::uint32_t width, const std::uint32_t height)
    {
        if (width == 0 || height == 0)
        {
            return;
        }
        if (m_has_acquired_image)
        {
            throw std::logic_error("Present the acquired swapchain image before resizing.");
        }

        if (m_handle && (width != m_descriptor.width || height != m_descriptor.height))
        {
            RHIBackend::active().resize_swapchain(m_handle, width, height);
            m_descriptor.width = width;
            m_descriptor.height = height;
        }
    }

    void RHISwapchain::set_present_mode(const RHIPresentMode mode)
    {
        if (!m_handle || m_has_acquired_image)
        {
            throw std::logic_error("Change presentation mode between frames.");
        }
        if (m_descriptor.present_mode == mode)
        {
            return;
        }

        RHIBackend::active().set_swapchain_present_mode(m_handle, mode);
        m_descriptor.present_mode = mode;
    }

    std::uint32_t RHISwapchain::acquire_next_image()
    {
        if (!m_handle)
        {
            throw std::logic_error("Cannot acquire from an invalid swapchain.");
        }
        if (m_has_acquired_image)
        {
            throw std::logic_error("A swapchain image is already acquired.");
        }

        const std::uint32_t image_index = RHIBackend::active().acquire_next_image(m_handle);
        m_has_acquired_image = true;
        return image_index;
    }

    void RHISwapchain::present()
    {
        if (!m_handle)
        {
            throw std::logic_error("Cannot present an invalid swapchain.");
        }
        if (!m_has_acquired_image)
        {
            throw std::logic_error("Acquire a swapchain image before presenting.");
        }

        RHIBackend::active().present(m_handle);
        m_has_acquired_image = false;
    }

    void RHISwapchain::reset()
    {
        if (m_handle)
        {
            RHIBackend::active().destroy_swapchain(m_handle);
            m_handle = 0;
        }
    }
}
