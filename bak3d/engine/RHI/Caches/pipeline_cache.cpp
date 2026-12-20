#include "pipeline_cache.h"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <type_traits>

namespace RHI
{
    std::size_t RHIPipelineCache::PipelineHash::operator()(const RHIPipelineDescriptor& d) const
    {
        std::size_t hash = 0;
        auto add = [&](auto value)
        {
            using T = decltype(value);
            hash ^= std::hash<T>{}(value) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
        };
        add(d.type);
        for (auto shader : d.shader_modules) add(shader);
        add(d.topology); add(d.cull_mode); add(d.blend_mode);
        add(d.depth_test); add(d.depth_write); add(d.depth_compare);
        add(d.vertex_input.bindings.size());
        for (const auto& b : d.vertex_input.bindings) { add(b.binding); add(b.stride); add(b.instance_step_rate); }
        add(d.vertex_input.attributes.size());
        for (const auto& a : d.vertex_input.attributes) { add(a.location); add(a.binding); add(a.format); add(a.offset); }
        add(d.color_blend_attachments.size());
        for (const auto& b : d.color_blend_attachments)
        {
            add(b.enabled); add(b.source_color); add(b.destination_color); add(b.source_alpha); add(b.destination_alpha);
            add(b.color_operation); add(b.alpha_operation);
            for (bool mask : b.write_mask) add(mask);
        }
        add(d.binding_layout.size());
        for (const auto& b : d.binding_layout) { add(b.type); add(b.slot); add(b.required); }
        add(d.front_face); add(d.fill_mode); add(d.depth_bias_enabled); add(d.depth_bias_constant); add(d.depth_bias_slope);
        add(d.stencil_test);
        auto face = [&](const RHIStencilFace& f)
        {
            add(f.compare); add(f.fail); add(f.depth_fail); add(f.pass); add(f.reference); add(f.read_mask); add(f.write_mask);
        };
        face(d.stencil_front); face(d.stencil_back); add(d.reflect_bindings);
        return hash;
    }

    std::shared_ptr<RHIShaderModule> RHIPipelineCache::get_shader(const RHIShaderStage stage, const std::string& source, const std::string& name)
    {
        const auto key = std::make_pair(stage, source);
        if (const auto it = m_shaders.find(key); it != m_shaders.end()) return it->second;
        auto shader = std::make_shared<RHIShaderModule>(stage, source.c_str(), name.c_str());
        m_shaders.emplace(key, shader);
        return shader;
    }

    std::shared_ptr<RHIPipeline> RHIPipelineCache::get_pipeline(const RHIPipelineDescriptor& descriptor)
    {
        if (!std::isfinite(descriptor.depth_bias_constant) || !std::isfinite(descriptor.depth_bias_slope))
            throw std::invalid_argument("Pipeline depth bias must be finite.");
        for (const auto handle : descriptor.shader_modules)
        {
            if (handle && !std::ranges::any_of(m_shaders, [&](const auto& entry) { return entry.second->get_handle() == handle; }))
                throw std::invalid_argument("Cached pipelines require shaders owned by this cache.");
        }
        auto key = descriptor;
        key.debug_name.clear();
        if (const auto it = m_pipelines.find(key); it != m_pipelines.end()) return it->second;
        auto pipeline = std::make_shared<RHIPipeline>(descriptor);
        m_pipelines.emplace(std::move(key), pipeline);
        return pipeline;
    }

    void RHIPipelineCache::clear()
    {
        m_pipelines.clear();
        m_shaders.clear();
    }
}
