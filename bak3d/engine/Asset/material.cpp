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

#include <fstream>
#include <json.hpp>

#include "file_loader.h"
#include "resource_manager.h"
#include "shader.h"

using namespace std;
using ordered_json = nlohmann::ordered_json;

namespace
{
    glm::vec2 json_to_vec2(const nlohmann::json& v)
    {
        return { v[0].get<float>(), v[1].get<float>() };
    }

    glm::vec3 json_to_vec3(const nlohmann::json& v)
    {
        return { v[0].get<float>(), v[1].get<float>(), v[2].get<float>() };
    }

    glm::vec4 json_to_vec4(const nlohmann::json& v)
    {
        return { v[0].get<float>(), v[1].get<float>(), v[2].get<float>(), v[3].get<float>() };
    }

    glm::mat2 json_to_mat2(const nlohmann::json& v)
    {
        return glm::mat2{
            v[0].get<float>(), v[1].get<float>(),
            v[2].get<float>(), v[3].get<float>()
        };
    }

    glm::mat3 json_to_mat3(const nlohmann::json& v)
    {
        return glm::mat3{
            v[0].get<float>(), v[1].get<float>(), v[2].get<float>(),
            v[3].get<float>(), v[4].get<float>(), v[5].get<float>(),
            v[6].get<float>(), v[7].get<float>(), v[8].get<float>()
        };
    }

    glm::mat4 json_to_mat4(const nlohmann::json& v)
    {
        return glm::mat4{
            v[0].get<float>(),  v[1].get<float>(),  v[2].get<float>(),  v[3].get<float>(),
            v[4].get<float>(),  v[5].get<float>(),  v[6].get<float>(),  v[7].get<float>(),
            v[8].get<float>(),  v[9].get<float>(),  v[10].get<float>(), v[11].get<float>(),
            v[12].get<float>(), v[13].get<float>(), v[14].get<float>(), v[15].get<float>()
        };
    }

    const unordered_map<string, MaterialPropertyType> TYPE_BY_NAME =
    {
        {"bool", MaterialPropertyType::Bool}, {"int", MaterialPropertyType::Int}, {"uint", MaterialPropertyType::UInt},
        {"float", MaterialPropertyType::Float}, {"vec2", MaterialPropertyType::Vec2}, {"vec3", MaterialPropertyType::Vec3},
        {"vec4", MaterialPropertyType::Vec4}, {"mat2", MaterialPropertyType::Mat2}, {"mat3", MaterialPropertyType::Mat3},
        {"mat4", MaterialPropertyType::Mat4}, {"sampler2D", MaterialPropertyType::Sampler2D}, {"samplerCube", MaterialPropertyType::SamplerCube}
    };

    aiTextureType get_texture_slot_by_name(const string& uniform_name, const MaterialPropertyType type)
    {
        if (type == MaterialPropertyType::SamplerCube)
            return aiTextureType_DIFFUSE;
        if (uniform_name == "material.diffuse_texture")
            return aiTextureType_DIFFUSE;
        if (uniform_name == "material.specular_texture")
            return aiTextureType_SPECULAR;
        if (uniform_name == "material.normal_texture")
            return aiTextureType_NORMALS;
        return aiTextureType_NONE;
    }

    constexpr pair<const char*, MaterialPropertyDisplayType> DISPLAY_NAMES[] =
    {
        {"default", MaterialPropertyDisplayType::Default}, {"bool", MaterialPropertyDisplayType::Bool}, {"float", MaterialPropertyDisplayType::Float}, {"vec3", MaterialPropertyDisplayType::Vec3}, {"transform3", MaterialPropertyDisplayType::Transform3},
        {"color3", MaterialPropertyDisplayType::Color3}, {"color4", MaterialPropertyDisplayType::Color4}, {"channels", MaterialPropertyDisplayType::Channels}, {"texture", MaterialPropertyDisplayType::Texture}, {"cubemap", MaterialPropertyDisplayType::Cubemap}
    };
}

Material::Material(const string& path, const string& file_name, const ShaderRef& shader)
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

Material::Material(const Material& other_material)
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

void Material::load_from_file(const string& path)
{
    ifstream file(path);
    if (!file.is_open())
    {
        throw runtime_error("Cannot open material: " + path);
    }

    ordered_json j;
    file >> j;

    const string material_name = FileLoader::get_name_from_path(path);
    const string shader_name = j.at("shader").get<string>();

    m_shader = ResourceManager::get_shader(shader_name);
    m_is_default = j.value("is_default", true);
    m_properties.clear();

    for (auto& [uniform_name, entry] : j.at("uniforms").items())
    {
        const string type = entry.at("type").get<string>();
        const auto& val = entry.at("value");
        const auto type_it = TYPE_BY_NAME.find(type);
        if (type_it == TYPE_BY_NAME.end())
        {
            throw runtime_error("Unknown uniform type: " + type);
        }

        if      (type == "bool")  set_bool (uniform_name, val.get<bool>());
        else if (type == "int")   set_int  (uniform_name, val.get<int>());
        else if (type == "uint")  set_uint (uniform_name, val.get<unsigned int>());
        else if (type == "float") set_float(uniform_name, val.get<float>());
        else if (type == "vec2")  set_vec2 (uniform_name, json_to_vec2(val));
        else if (type == "vec3")  set_vec3 (uniform_name, json_to_vec3(val));
        else if (type == "vec4")  set_vec4 (uniform_name, json_to_vec4(val));
        else if (type == "mat2")  set_mat2 (uniform_name, json_to_mat2(val));
        else if (type == "mat3")  set_mat3 (uniform_name, json_to_mat3(val));
        else if (type == "mat4")  set_mat4 (uniform_name, json_to_mat4(val));
        else if (type == "sampler2D")
        {
            const string texture_name = val.get<string>();
            const aiTextureType slot = get_texture_slot_by_name(uniform_name, MaterialPropertyType::Sampler2D);

            if (slot == aiTextureType_DIFFUSE)
            {
                set_int(uniform_name, 0);
            }
            else if (slot == aiTextureType_SPECULAR)
            {
                set_int(uniform_name, 1);
            }
            else if (slot == aiTextureType_NORMALS)
            {
                set_int(uniform_name, 2);
            }

            if (!texture_name.empty() && texture_name != "null" && ResourceManager::Textures.contains(texture_name))
            {
                m_texture_names[slot] = texture_name;
            }
        }
        else if (type == "samplerCube")
        {
            const string cubemap_name = val.get<string>();
            set_int(uniform_name, 0);
            if (!cubemap_name.empty() && cubemap_name != "null")
            {
                m_texture_names[aiTextureType_DIFFUSE] = cubemap_name;
            }
        }
        else
        {
            throw runtime_error("Unknown uniform type: " + type);
        }

        MaterialProperty property;
        property.name = uniform_name;
        property.type = type_it->second;
        property.texture_slot = get_texture_slot_by_name(uniform_name, property.type);
        property.is_hidden = entry.value("is_hidden", false);
        property.label = entry.value("label", string());
        if (entry.contains("channel_labels"))
        {
            property.channel_labels = entry.at("channel_labels").get<vector<string>>();
        }

        MaterialPropertyDisplayType display = MaterialPropertyDisplayType::Default;
        const string display_name = entry.value("classification", string("default"));
        MaterialPropertyDisplayType property_display_type = string_to_display_property_type(display_name);
        if (property_display_type == MaterialPropertyDisplayType::Default)
        {
            B3D_LOG_WARNING("Material '%s': invalid classification '%s' for uniform '%s' (%s). Falling back to default.", path.c_str(), display_name.c_str(), uniform_name.c_str(), type.c_str());
            display = MaterialPropertyDisplayType::Default;
        }
        property.display_type = property_display_type;

        m_properties.push_back(std::move(property));
    }

    apply();
}

void Material::save_to_file() const
{
    if (m_path.empty())
    {
        B3D_LOG_ERROR("Material has no path to save to.");
        return;
    }
    if (m_is_default)
    {
        B3D_LOG_WARNING("Default materials are read-only. Not saving '%s'.", m_path.c_str());
        return;
    }

    // Create directories if they don't exist
    std::filesystem::create_directories(std::filesystem::path(m_path).parent_path());

    ordered_json j;

    j["shader"] = m_shader->get_object_name();
    j["is_default"] = m_is_default;

    ordered_json uniforms;
    const auto vec_to_json = [](const auto& v) { ordered_json a = ordered_json::array(); for (int i = 0; i < v.length(); ++i) a.push_back(v[i]); return a; };
    const auto mat_to_json = [](const auto& m) { ordered_json a = ordered_json::array(); for (int c = 0; c < m.length(); ++c) for (int r = 0; r < m[c].length(); ++r) a.push_back(m[c][r]); return a; };

    for (const auto& [name, type, display_type, texture_slot, is_hidden, label, channel_labels] : m_properties)
    {
        const string& n = name;
        ordered_json entry;
        switch (type)
        {
            case MaterialPropertyType::Bool:  entry = { {"type", "bool"},  {"value", m_uniform_flags.at(n)} }; break;
            case MaterialPropertyType::Int:   entry = { {"type", "int"},   {"value", m_int_uniforms.at(n)} }; break;
            case MaterialPropertyType::UInt:  entry = { {"type", "uint"},  {"value", m_uint_uniforms.at(n)} }; break;
            case MaterialPropertyType::Float: entry = { {"type", "float"}, {"value", m_float_uniforms.at(n)} }; break;
            case MaterialPropertyType::Vec2:  entry = { {"type", "vec2"},  {"value", vec_to_json(m_vec2_uniforms.at(n))} }; break;
            case MaterialPropertyType::Vec3:  entry = { {"type", "vec3"},  {"value", vec_to_json(m_vec3_uniforms.at(n))} }; break;
            case MaterialPropertyType::Vec4:  entry = { {"type", "vec4"},  {"value", vec_to_json(m_vec4_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat2:  entry = { {"type", "mat2"},  {"value", mat_to_json(m_mat2_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat3:  entry = { {"type", "mat3"},  {"value", mat_to_json(m_mat3_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat4:  entry = { {"type", "mat4"},  {"value", mat_to_json(m_mat4_uniforms.at(n))} }; break;
            case MaterialPropertyType::Sampler2D:
            case MaterialPropertyType::SamplerCube:
            {
                const string texture_value = m_texture_names.contains(texture_slot) ? m_texture_names.at(texture_slot) : string("null");
                entry = { {"type", type == MaterialPropertyType::Sampler2D ? "sampler2D" : "samplerCube"}, {"value", texture_value} };
                break;
            }
        }
        entry["classification"] = display_property_type_to_string(display_type);
        entry["is_hidden"] = is_hidden;
        if (!label.empty())
        {
            entry["label"] = label;
        }
        if (!channel_labels.empty())
        {
            entry["channel_labels"] = channel_labels;
        }
        uniforms[n] = std::move(entry);
    }
    j["uniforms"] = uniforms;

    // Write to file
    std::ofstream file(m_path);
    if (!file.is_open())
    {
        B3D_LOG_ERROR("Could not open material file for writing: %s", m_path.c_str());
        return;
    }

    file << j.dump(4); // 4 = indent spaces
    B3D_LOG_INFO("Material saved to: %s", m_path.c_str());
}

void Material::apply()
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

void Material::bind_textures_cache()
{
    if (m_texture_names.empty())
    {
        return;
    }

    Texture2D::unbind_all(m_texture_names.size());

    for (const auto& [type, value] : m_texture_names)
    {
        const TextureRef texture = ResourceManager::get_texture(value);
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

std::string Material::get_texture_by_type(const aiTextureType& texture_type)
{
    return m_texture_names[texture_type];
}

void Material::set_texture_by_type(const aiTextureType& texture_type, const std::string& texture_name)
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

void Material::remove_texture_by_type(const aiTextureType& key_name)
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

bool Material::has_uniform(const std::string& key_name) const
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
}*/
