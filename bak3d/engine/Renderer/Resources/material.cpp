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

#include "material.h"

#include "shader.h"
#include "texture.h"

#include "Common/logger.h"

#include "Renderer/renderer_resources.h"

using namespace std;

namespace
{
    // dst[key] = value for every authored entry; keys only in dst (runtime values) are untouched
    template<typename Map>
    void merge(Map& dst, const Map& src)
    {
        for (const auto& [key, value] : src)
        {
            dst[key] = value;
        }
    }

    // Textures and cubemaps live in separate maps. A material slot can reference either (skybox uses a cubemap).
    TextureRef find_texture(const string& name)
    {
        if (RenderResources::Textures.contains(name))
        {
            return RenderResources::get_texture(name);
        }
        if (RenderResources::Cubemaps.contains(name))
        {
            return RenderResources::get_cubemap(name);
        }
        return TextureRef();
    }
}

MaterialModule::MaterialModule(const MaterialDescriptor& material_descriptor)
    : RenderResource(material_descriptor.name, material_descriptor.source_id)
{
    update_from(material_descriptor);
}

void MaterialModule::update_from(const MaterialDescriptor& material_descriptor)
{
    // Shader: resolved by name. Uploaded before materials (AssetUploader::upload_all order) and hot-swap safe afterwards.
    if (RenderResources::Shaders.contains(material_descriptor.shader_name))
    {
        m_shader = RenderResources::get_shader(material_descriptor.shader_name);
    }
    else
    {
        m_shader = ShaderRef();
        B3D_LOG_WARNING("Material '%s': shader '%s' is not uploaded.", get_object_name().c_str(), material_descriptor.shader_name.c_str());
    }

    // Authored uniforms
    merge(m_uniforms.flag_uniforms, material_descriptor.uniforms.flag_uniforms);
    merge(m_uniforms.int_uniforms, material_descriptor.uniforms.int_uniforms);
    merge(m_uniforms.uint_uniforms, material_descriptor.uniforms.uint_uniforms);
    merge(m_uniforms.flag_uniforms, material_descriptor.uniforms.flag_uniforms);
    merge(m_uniforms.vec2_uniforms, material_descriptor.uniforms.vec2_uniforms);
    merge(m_uniforms.vec3_uniforms, material_descriptor.uniforms.vec3_uniforms);
    merge(m_uniforms.vec4_uniforms, material_descriptor.uniforms.vec4_uniforms);
    merge(m_uniforms.mat2_uniforms, material_descriptor.uniforms.mat2_uniforms);
    merge(m_uniforms.mat3_uniforms, material_descriptor.uniforms.mat3_uniforms);
    merge(m_uniforms.mat4_uniforms, material_descriptor.uniforms.mat4_uniforms);

    m_textures.clear();
    for (const auto& [slot, texture_name] : material_descriptor.textures)
    {
        TextureRef texture = find_texture(texture_name);
        if (!texture.is_valid())
        {
            B3D_LOG_WARNING("Material '%s': texture '%s' is not uploaded.", get_object_name().c_str(), texture_name.c_str());
        }
        m_textures[slot] = std::move(texture);
    }
}

void MaterialModule::apply()
{
    if (!m_shader.is_valid())
    {
        return;
    }

    m_shader->use();

    for (const auto& [name, value] : m_uniforms.flag_uniforms)
    {
        m_shader->set_bool(name, value);
    }
    for (const auto& [name, value] : m_uniforms.uint_uniforms)
    {
        m_shader->set_uint(name, value);
    }
    for (const auto& [name, value] : m_uniforms.int_uniforms)
    {
        m_shader->set_int(name, value);
    }
    for (const auto& [name, value] : m_uniforms.float_uniforms)
    {
        m_shader->set_float(name, value);
    }
    for (const auto& [name, value] : m_uniforms.vec2_uniforms)
    {
        m_shader->set_vec2(name, value);
    }
    for (const auto& [name, value] : m_uniforms.vec3_uniforms)
    {
        m_shader->set_vec3(name, value);
    }
    for (const auto& [name, value] : m_uniforms.vec4_uniforms)
    {
        m_shader->set_vec4(name, value);
    }
    for (const auto& [name, value] : m_uniforms.mat2_uniforms)
    {
        m_shader->set_mat2(name, value);
    }
    for (const auto& [name, value] : m_uniforms.mat3_uniforms)
    {
        m_shader->set_mat3(name, value);
    }
    for (const auto& [name, value] : m_uniforms.mat4_uniforms)
    {
        m_shader->set_mat4(name, value);
    }
}

void MaterialModule::bind_textures_cache()
{
    if (m_textures.empty())
    {
        return;
    }

    Texture2D::unbind_all(static_cast<int>(m_textures.size()));

    for (const auto& [slot, texture] : m_textures)
    {
        if (!texture.is_valid())
        {
            continue;
        }

        switch (slot)
        {
            case TextureSlotType::Diffuse:
                if (get_flag("material.use_diffuse_texture"))
                {
                    texture->bind(0);
                    set_int("material.diffuse_texture", 0);
                }
                break;
            case TextureSlotType::Specular:
                if (get_flag("material.use_specular_texture"))
                {
                    texture->bind(1);
                    set_int("material.specular_texture", 1);
                }
                break;
            case TextureSlotType::Normal:
                if (get_flag("material.use_normal_texture"))
                {
                    texture->bind(2);
                    set_int("material.normal_texture", 2);
                }
                break;
            case TextureSlotType::None:
            default:
                break;
        }
    }
}

bool MaterialModule::get_flag(const string& key) const
{
    const auto it = m_uniforms.flag_uniforms.find(key);
    return it != m_uniforms.flag_uniforms.end() && it->second;
}

bool MaterialModule::has_texture(const TextureSlotType slot) const
{
    const auto it = m_textures.find(slot);
    return it != m_textures.end() && it->second.is_valid();
}