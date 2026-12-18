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

#include "resource_bindings.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>

#include "pipeline.h"

namespace
{
    std::size_t uniform_type_size(const RHI::RHIUniformType type)
    {
        switch (type)
        {
            case RHI::RHIUniformType::Bool: return sizeof(std::int32_t);
            case RHI::RHIUniformType::Int: return sizeof(std::int32_t);
            case RHI::RHIUniformType::UInt: return sizeof(std::uint32_t);
            case RHI::RHIUniformType::Float: return sizeof(float);
            case RHI::RHIUniformType::Vec2: return sizeof(float) * 2;
            case RHI::RHIUniformType::Vec3: return sizeof(float) * 3;
            case RHI::RHIUniformType::Vec4: return sizeof(float) * 4;
            case RHI::RHIUniformType::Mat2: return sizeof(float) * 4;
            case RHI::RHIUniformType::Mat3: return sizeof(float) * 9;
            case RHI::RHIUniformType::Mat4: return sizeof(float) * 16;
        }
        throw std::invalid_argument("Invalid RHI uniform type.");
    }
}

namespace RHI
{
    void RHIResourceBindings::set_buffer(const std::uint32_t slot, const std::uint64_t handle, const RHIBufferTarget target)
    {
        if (!handle || (target != RHIBufferTarget::Uniform && target != RHIBufferTarget::Storage && target != RHIBufferTarget::AtomicCounter))
        {
            throw std::invalid_argument("Resource binding requires a valid uniform, storage, or atomic counter buffer.");
        }

        const auto it = std::ranges::find_if(m_buffers, [slot, target](const auto& binding)
        {
            return binding.slot == slot && binding.target == target;
        });

        if (it == m_buffers.end())
        {
            m_buffers.push_back({ .slot = slot, .handle = handle, .target = target });
        }
        else
        {
            it->handle = handle;
        }
    }

    void RHIResourceBindings::set_texture(const std::uint32_t slot, const std::uint64_t texture, const RHITextureDimension dimension, const std::uint64_t sampler)
    {
        if (!texture)
        {
            throw std::invalid_argument("Resource binding requires a valid texture.");
        }

        if (const auto it = std::ranges::find_if(m_textures, [slot](const auto& binding) { return binding.slot == slot; }); it == m_textures.end())
        {
            m_textures.push_back({ slot, texture, sampler, dimension });
        }
        else
        {
            *it = {.slot = slot, .texture = texture, .sampler = sampler, .dimension = dimension };
        }
    }

    void RHIResourceBindings::set_uniform(const std::string& name, const RHIUniformType type, const void* data, const std::uint32_t count)
    {
        if (name.empty() || !data || count == 0)
        {
            throw std::invalid_argument("Uniform binding needs a name, data, and non-zero count.");
        }

        UniformValue value { .name = name, .type = type, .count = count, .bytes = std::vector<std::byte>(uniform_type_size(type) * count) };

        std::memcpy(value.bytes.data(), data, value.bytes.size());
        if (const auto it = std::ranges::find_if(m_uniforms, [&name](const auto& uniform) { return uniform.name == name; }); it == m_uniforms.end())
        {
            m_uniforms.push_back(std::move(value));
        }
        else
        {
            *it = std::move(value);
        }
    }

    void RHIResourceBindings::clear()
    {
        m_buffers.clear();
        m_textures.clear();
        m_uniforms.clear();
    }

    void RHIResourceBindings::apply(const RHIPipeline& pipeline) const
    {
        for (const auto& requirement : pipeline.get_descriptor().binding_layout)
        {
            if (!requirement.required) continue;
            bool found = false;
            if (requirement.type == RHIBindingType::Texture)
            {
                found = std::ranges::any_of(m_textures, [&](const auto& binding) { return binding.slot == requirement.slot; });
            }
            else
            {
                RHIBufferTarget target;
                switch (requirement.type)
                {
                case RHIBindingType::UniformBuffer: target = RHIBufferTarget::Uniform; break;
                case RHIBindingType::StorageBuffer: target = RHIBufferTarget::Storage; break;
                case RHIBindingType::AtomicCounter: target = RHIBufferTarget::AtomicCounter; break;
                default: throw std::invalid_argument("Invalid shader binding type.");
                }
                found = std::ranges::any_of(m_buffers, [&](const auto& binding)
                {
                    return binding.slot == requirement.slot && binding.target == target;
                });
            }
            if (!found)
            {
                throw std::invalid_argument("Missing required shader resource binding at slot " + std::to_string(requirement.slot) + ".");
            }
        }
        auto& backend = RHIBackend::active();

        for (const auto& binding : m_buffers)
        {
            backend.bind_buffer_at(binding.handle, binding.target, binding.slot);
        }
        for (const auto& binding : m_textures)
        {
            backend.bind_texture(binding.texture, binding.dimension, binding.slot);
            backend.bind_sampler(binding.sampler, binding.slot);
        }
        for (const auto& uniform : m_uniforms)
        {
            backend.set_uniform(pipeline.get_handle(), uniform.name.c_str(), uniform.type, uniform.bytes.data(), uniform.count);
        }
    }
}
