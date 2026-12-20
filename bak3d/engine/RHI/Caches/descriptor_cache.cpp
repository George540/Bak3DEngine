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

#include "descriptor_cache.h"

#include <algorithm>
#include <functional>

#include "RHI/Backends/rhi_backend.h"
#include "RHI/Resources/resource_bindings.h"

namespace RHI
{
    std::shared_ptr<const RHIResourceBindings> RHIDescriptorCache::get(const RHIResourceBindings& bindings)
    {
        const auto epoch = RHIBackend::active().resource_epoch();

        if (epoch != m_epoch)
        {
            clear();
            m_epoch = epoch;
        }

        // Bound metadata growth when frequently changing bindings are short-lived.
        if (m_entries.size() >= 1024)
        {
            for (auto it = m_entries.begin(); it != m_entries.end();)
            {
                std::erase_if(it->second, [](const auto& entry)
                {
                    return entry.expired();
                });

                if (it->second.empty())
                {
                    it = m_entries.erase(it);
                }
                else
                {
                    ++it;
                }
            }
            if (m_entries.size() >= 1024)
            {
                m_entries.clear();
            }
        }

        auto normalized = bindings;
        std::ranges::sort(normalized.m_buffers, {}, [](const auto& b) { return std::pair(b.target, b.slot); });
        std::ranges::sort(normalized.m_textures, {}, &RHIResourceBindings::TextureBinding::slot);
        std::ranges::sort(normalized.m_uniforms, {}, &RHIResourceBindings::UniformValue::name);

        std::size_t hash = 0;
        auto add = [&](auto value)
        {
            hash ^= std::hash<decltype(value)>{}(value) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
        };

        add(normalized.m_buffers.size());
        for (const auto& b : normalized.m_buffers)
        {
            add(b.slot);
            add(b.target);
            add(b.handle);
        }

        add(normalized.m_textures.size());
        for (const auto& t : normalized.m_textures)
        {
            add(t.slot);
            add(t.texture);
            add(t.sampler); add
            (t.dimension);
        }

        add(normalized.m_uniforms.size());
        for (const auto& u : normalized.m_uniforms)
        {
            add(u.name);
            add(u.type);
            add(u.count);
            
            for (auto byte : u.bytes)
            {
                add(std::to_integer<unsigned char>(byte));
            }
        }

        auto& bucket = m_entries[hash];
        for (auto it = bucket.begin(); it != bucket.end();)
        {
            if (auto entry = it->lock())
            {
                if (*entry == normalized)
                {
                    return entry;
                }
                ++it;
            }
            else
            {
                it = bucket.erase(it);
            }
        }

        auto entry = std::make_shared<const RHIResourceBindings>(std::move(normalized));
        bucket.push_back(entry);
        return entry;
    }

    void RHIDescriptorCache::clear()
    {
        m_entries.clear();
    }
}
