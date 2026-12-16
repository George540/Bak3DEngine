/*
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
=========================================================================== #1#

#include "material.h"

#include <fstream>
#include <json.hpp>
#include "file_loader.h"
#include "resource_manager.h"
#include "shader.h"

using namespace std;
using ordered_json = nlohmann::ordered_json;

namespace
{
    constexpr pair<const char*, MaterialPropertyDisplayType> DISPLAY_NAMES[] =
    {
        {"default", MaterialPropertyDisplayType::Default}, {"bool", MaterialPropertyDisplayType::Bool}, {"float", MaterialPropertyDisplayType::Float}, {"vec3", MaterialPropertyDisplayType::Vec3}, {"transform3", MaterialPropertyDisplayType::Transform3},
        {"color3", MaterialPropertyDisplayType::Color3}, {"color4", MaterialPropertyDisplayType::Color4}, {"channels", MaterialPropertyDisplayType::Channels}, {"texture", MaterialPropertyDisplayType::Texture}, {"cubemap", MaterialPropertyDisplayType::Cubemap}
    };
}

MaterialAsset::MaterialAsset(const string& path, const string& file_name, const ShaderAssetRef& shader)
    : Asset(path, file_name)
{
    if (shader)
    {
        m_shader = shader;
    }
    else
    {
        load_from_file(path);
    }
}

MaterialAsset::MaterialAsset(const MaterialAsset& other_material)
    : Asset(other_material.get_path(), other_material.get_file_name() + "_copy")
{
    m_shader = other_material.m_shader;
    m_is_default = other_material.m_is_default;
    
    m_uniform_flags = other_material.m_uniform_flags;
    m_int_uniforms = other_material.m_int_uniforms;
    m_uint_uniforms = other_material.m_uint_uniforms;
    m_float_uniforms = other_material.m_float_uniforms;
    m_vec2_uniforms = other_material.m_vec2_uniforms;
    m_vec3_uniforms = other_material.m_vec3_uniforms;
    m_vec4_uniforms = other_material.m_vec4_uniforms;
    m_mat2_uniforms = other_material.m_mat2_uniforms;
    m_mat3_uniforms = other_material.m_mat3_uniforms;
    m_mat4_uniforms = other_material.m_mat4_uniforms;

    m_properties = other_material.m_properties;
}

void MaterialAsset::apply()
{
    if (!m_shader) return;

    m_shader->use();

    for (const auto& [name, value] : m_uniform_flags)
    {
        m_shader->set_bool(name, value);
    }

    for (const auto& [name, value] : m_uint_uniforms)
    {
        m_shader->set_uint(name, value);
    }

    for (const auto& [name, value] : m_int_uniforms)
    {
        m_shader->set_int(name, value);
    }

    for (const auto& [name, value] : m_float_uniforms)
    {
        m_shader->set_float(name, value);
    }

    for (const auto& [name, value] : m_vec2_uniforms)
    {
        m_shader->set_vec2(name, value);
    }

    for (const auto& [name, value] : m_vec3_uniforms)
    {
        m_shader->set_vec3(name, value);
    }

    for (const auto& [name, value] : m_vec4_uniforms)
    {
        m_shader->set_vec4(name, value);
    }

    for (const auto& [name, value] : m_mat2_uniforms)
    {
        m_shader->set_mat2(name, value);
    }

    for (const auto& [name, value] : m_mat3_uniforms)
    {
        m_shader->set_mat3(name, value);
    }

    for (const auto& [name, value] : m_mat4_uniforms)
    {
        m_shader->set_mat4(name, value);
    }
}

void MaterialAsset::bind_textures_cache()
{
    if (m_texture_names.empty())
    {
        return;
    }

    Texture2D::unbind_all(m_texture_names.size());

    for (const auto& [type, value] : m_texture_names)
    {
        const TextureAssetRef texture = ResourceManager::get_texture(value);
        if (get_bool("material.use_diffuse_texture") && type == aiTextureType_DIFFUSE)
        {
            texture->bind(0);
            set_int("material.diffuse_texture", 0);
        }
        if (get_bool("material.use_specular_texture") && type == aiTextureType_SPECULAR)
        {
            texture->bind(1);
            set_int("material.specular_texture", 1);
        }
        if (get_bool("material.use_normal_texture") && type == aiTextureType_NORMALS)
        {
            texture->bind(2);
            set_int("material.normal_texture", 2);
        }
    }
}

std::string MaterialAsset::get_texture_by_type(const aiTextureType& texture_type)
{
    return m_texture_names[texture_type];
}

void MaterialAsset::set_texture_by_type(const aiTextureType& texture_type, const std::string& texture_name)
{
    if (texture_name.empty())
    {
        return;
    }
    m_texture_names[texture_type] = texture_name;

    if (texture_type == aiTextureType_DIFFUSE)
    {
        set_int("material.diffuse_texture", 0);
        m_uniform_flags["material.use_diffuse_texture"] = true;
    }
    else if (texture_type == aiTextureType_SPECULAR)
    {
        set_int("material.specular_texture", 1);
        m_uniform_flags["material.use_specular_texture"] = true;
    }
    else if (texture_type == aiTextureType_NORMALS)
    {
        set_int("material.normal_texture", 2);
        m_uniform_flags["material.use_normal_texture"] = true;
    }
}

void MaterialAsset::remove_texture_by_type(const aiTextureType& key_name)
{
    if (!m_texture_names.contains(key_name))
        return;

    m_texture_names.erase(key_name);

    // Undo the sampler binding and disable the toggle so the shader falls back to the scalar surface parameter for this channel.
    if (key_name == aiTextureType_DIFFUSE)
    {
        m_uniform_flags["material.use_diffuse_texture"]  = false;
        m_int_uniforms.erase("material.diffuse_texture");
    }
    else if (key_name == aiTextureType_SPECULAR)
    {
        m_uniform_flags["material.use_specular_texture"] = false;
        m_int_uniforms.erase("material.specular_texture");
    }
    else if (key_name == aiTextureType_NORMALS)
    {
        m_uniform_flags["material.use_normal_texture"]   = false;
        m_int_uniforms.erase("material.normal_texture");
    }
}

bool MaterialAsset::has_uniform(const std::string& key_name) const
{
    return m_uniform_flags.contains(key_name)
            || m_int_uniforms.contains(key_name)
            || m_float_uniforms.contains(key_name)
            || m_vec2_uniforms.contains(key_name)
            || m_vec3_uniforms.contains(key_name)
            || m_vec4_uniforms.contains(key_name)
            || m_mat2_uniforms.contains(key_name)
            || m_mat3_uniforms.contains(key_name)
            || m_mat4_uniforms.contains(key_name);
}

/*void Material::add_property(std::string name, const MaterialPropertyType type, const aiTextureType slot)
{
    m_properties.push_back({ std::move(name), type, slot });
}#1#
*/
