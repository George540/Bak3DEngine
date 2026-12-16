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

#include "material_asset.h"

#include <fstream>
#include <json.hpp>

#include "Asset/asset_manager.h"
#include "Common/logger.h"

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
    TextureSlotType get_texture_slot_by_name(const string& n, const MaterialPropertyType type)
    {
        if (type == MaterialPropertyType::SamplerCube) return TextureSlotType::Diffuse;
        if (n == "material.diffuse_texture")  return TextureSlotType::Diffuse;
        if (n == "material.specular_texture") return TextureSlotType::Specular;
        if (n == "material.normal_texture")   return TextureSlotType::Normal;
        return TextureSlotType::None;
    }
}

MaterialAsset::MaterialAsset(const string& path, const string& file_name)
    : Asset(path, file_name)
{
    load_from_file(path);
}

MaterialAsset::MaterialAsset(const MaterialAsset& other)
    : Asset(other.get_path(), other.get_file_name() + "_copy"),
    m_shader_name(other.m_shader_name),
    m_is_default(other.m_is_default),
    m_uniforms(other.m_uniforms),
    m_properties(other.m_properties),
    m_textures(other.m_textures) {}

void MaterialAsset::load_from_file(const string& path)
{
    ifstream file(path);
    if (!file.is_open()) throw runtime_error("Cannot open material: " + path);
    ordered_json j; file >> j;

    m_shader_name = j.at("shader").get<string>();            // was: ResourceManager::get_shader(...)
    m_is_default = j.value("is_default", true);
    m_properties.clear();

    for (auto& [uniform_name, entry] : j.at("uniforms").items())
    {
        const string type = entry.at("type").get<string>();
        const auto& val = entry.at("value");
        const auto type_it = TYPE_BY_NAME.find(type);
        if (type_it == TYPE_BY_NAME.end()) throw runtime_error("Unknown uniform type: " + type);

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
            const TextureSlotType slot = get_texture_slot_by_name(uniform_name, MaterialPropertyType::Sampler2D);
            if (slot == TextureSlotType::Diffuse)
                set_int(uniform_name, 0);
            else if (slot == TextureSlotType::Specular)
                set_int(uniform_name, 1);
            else if (slot == TextureSlotType::Normal)
                set_int(uniform_name, 2);
            if (!texture_name.empty() && texture_name != "null" && AssetManager::Textures.contains(texture_name))
                m_textures[slot] = texture_name;
        }
        else if (type == "samplerCube")
        {
            const string cubemap_name = val.get<string>();
            set_int(uniform_name, 0);
            if (!cubemap_name.empty() && cubemap_name != "null")
            {
                m_textures[TextureSlotType::Diffuse] = cubemap_name;
            }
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
        const string display_name = entry.value("classification", string("default"));
        property.display_type = string_to_display_property_type(display_name);
        if (property.display_type == MaterialPropertyDisplayType::Default && display_name != "default")
        {
            B3D_LOG_WARNING("Material '%s': invalid classification '%s' for uniform '%s'. Falling back to default.", path.c_str(), display_name.c_str(), uniform_name.c_str());
        }

        m_properties.push_back(move(property));
    }
}

void MaterialAsset::save_to_file() const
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
    filesystem::create_directories(filesystem::path(m_path).parent_path());

    ordered_json j;

    j["shader"] = m_shader_name;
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
            case MaterialPropertyType::Bool:  entry = { {"type", "bool"},  {"value", m_uniforms.flag_uniforms.at(n)} }; break;
            case MaterialPropertyType::Int:   entry = { {"type", "int"},   {"value", m_uniforms.int_uniforms.at(n)} }; break;
            case MaterialPropertyType::UInt:  entry = { {"type", "uint"},  {"value", m_uniforms.uint_uniforms.at(n)} }; break;
            case MaterialPropertyType::Float: entry = { {"type", "float"}, {"value", m_uniforms.float_uniforms.at(n)} }; break;
            case MaterialPropertyType::Vec2:  entry = { {"type", "vec2"},  {"value", vec_to_json(m_uniforms.vec2_uniforms.at(n))} }; break;
            case MaterialPropertyType::Vec3:  entry = { {"type", "vec3"},  {"value", vec_to_json(m_uniforms.vec3_uniforms.at(n))} }; break;
            case MaterialPropertyType::Vec4:  entry = { {"type", "vec4"},  {"value", vec_to_json(m_uniforms.vec4_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat2:  entry = { {"type", "mat2"},  {"value", mat_to_json(m_uniforms.mat2_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat3:  entry = { {"type", "mat3"},  {"value", mat_to_json(m_uniforms.mat3_uniforms.at(n))} }; break;
            case MaterialPropertyType::Mat4:  entry = { {"type", "mat4"},  {"value", mat_to_json(m_uniforms.mat4_uniforms.at(n))} }; break;
            case MaterialPropertyType::Sampler2D:
            case MaterialPropertyType::SamplerCube:
            {
                const string texture_value = m_textures.contains(texture_slot) ? m_textures.at(texture_slot) : "null";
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
        uniforms[n] = move(entry);
    }
    j["uniforms"] = uniforms;

    // Write to file
    ofstream file(m_path);
    if (!file.is_open())
    {
        B3D_LOG_ERROR("Could not open material file for writing: %s", m_path.c_str());
        return;
    }

    file << j.dump(4); // 4 = indent spaces
    B3D_LOG_INFO("Material saved to: %s", m_path.c_str());
}

bool MaterialAsset::has_uniform(const string& key_name) const
{
    return m_uniforms.flag_uniforms.contains(key_name)
        || m_uniforms.int_uniforms.contains(key_name)
        || m_uniforms.uint_uniforms.contains(key_name)
        || m_uniforms.float_uniforms.contains(key_name)
        || m_uniforms.vec2_uniforms.contains(key_name)
        || m_uniforms.vec3_uniforms.contains(key_name)
        || m_uniforms.vec4_uniforms.contains(key_name)
        || m_uniforms.mat2_uniforms.contains(key_name)
        || m_uniforms.mat3_uniforms.contains(key_name)
        || m_uniforms.mat4_uniforms.contains(key_name);
}

void MaterialAsset::set_texture_by_type(const TextureSlotType slot, const string& texture_name)
{
    if (texture_name.empty())
    {
        return;
    }
    m_textures[slot] = texture_name;

    if (slot == TextureSlotType::Diffuse)
    {
        set_int("material.diffuse_texture", 0);
        m_uniforms.flag_uniforms["material.use_diffuse_texture"]  = true;
    }
    else if (slot == TextureSlotType::Specular)
    {
        set_int("material.specular_texture", 1);
        m_uniforms.flag_uniforms["material.use_specular_texture"] = true;
    }
    else if (slot == TextureSlotType::Normal)
    { set_int("material.normal_texture", 2);
        m_uniforms.flag_uniforms["material.use_normal_texture"] = true;
    }
}

void MaterialAsset::remove_texture_by_type(const TextureSlotType slot)
{
    if (!m_textures.erase(slot))
    {
        return;
    }
    if (slot == TextureSlotType::Diffuse)
    {
        m_uniforms.flag_uniforms["material.use_diffuse_texture"]  = false;
        m_uniforms.int_uniforms.erase("material.diffuse_texture");
    }
    else if (slot == TextureSlotType::Specular)
    {
        m_uniforms.flag_uniforms["material.use_specular_texture"] = false;
        m_uniforms.int_uniforms.erase("material.specular_texture");
    }
    else if (slot == TextureSlotType::Normal)
    {
        m_uniforms.flag_uniforms["material.use_normal_texture"] = false;
        m_uniforms.int_uniforms.erase("material.normal_texture");
    }
}
