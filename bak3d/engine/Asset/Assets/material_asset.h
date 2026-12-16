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

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "Asset/asset.h"
#include "Common/resource_data.h"

/*
 * Material Property Types that are found within its shader
 */
enum class MaterialPropertyType : uint8_t
{
    Bool,
    Int,
    UInt,
    Float,
    Vec2,
    Vec3,
    Vec4,
    Mat2,
    Mat3,
    Mat4,
    Sampler2D,
    SamplerCube
};

enum class MaterialPropertyDisplayType : uint8_t
{
    Default,
    Bool,
    Int,
    UInt,
    Float,
    Vec2,
    Vec3,
    Vec4,
    Mat2,
    Mat3,
    Mat4,
    Transform3,
    Tranform4,
    Color3,
    Color4,
    Channels,
    Texture,
    Cubemap
};

/*
 * Ordered descriptor of one uniform as declared in the material file. Values live in the typed maps.
 */
struct MaterialProperty
{
    std::string name;
    MaterialPropertyType type;
    MaterialPropertyDisplayType display_type = MaterialPropertyDisplayType::Default;
    TextureSlotType texture_slot = TextureSlotType::None; // samplers only
    bool is_hidden = false;
    std::string label;
    std::vector<std::string> channel_labels;
};

 constexpr std::string_view display_property_type_to_string(MaterialPropertyDisplayType type) noexcept
{
    switch (type)
    {
        case MaterialPropertyDisplayType::Default:    return "default";
        case MaterialPropertyDisplayType::Bool:       return "bool";
        case MaterialPropertyDisplayType::Int:        return "int";
        case MaterialPropertyDisplayType::UInt:       return "uInt";
        case MaterialPropertyDisplayType::Float:      return "float";
        case MaterialPropertyDisplayType::Vec2:       return "vec2";
        case MaterialPropertyDisplayType::Vec3:       return "vec3";
        case MaterialPropertyDisplayType::Vec4:       return "vec4";
        case MaterialPropertyDisplayType::Mat2:       return "mat2";
        case MaterialPropertyDisplayType::Mat3:       return "mat3";
        case MaterialPropertyDisplayType::Mat4:       return "mat4";
        case MaterialPropertyDisplayType::Transform3: return "transform3";
        case MaterialPropertyDisplayType::Tranform4:  return "tranform4";
        case MaterialPropertyDisplayType::Color3:     return "color3";
        case MaterialPropertyDisplayType::Color4:     return "color4";
        case MaterialPropertyDisplayType::Channels:   return "channels";
        case MaterialPropertyDisplayType::Texture:    return "texture";
        case MaterialPropertyDisplayType::Cubemap:    return "cubemap";
    }
    return "unknown";
}

constexpr MaterialPropertyDisplayType string_to_display_property_type(std::string_view property_label_name) noexcept
{
    if (property_label_name == "bool")       return MaterialPropertyDisplayType::Bool;
    if (property_label_name == "int")        return MaterialPropertyDisplayType::Int;
    if (property_label_name == "uint")       return MaterialPropertyDisplayType::UInt;
    if (property_label_name == "float")      return MaterialPropertyDisplayType::Float;
    if (property_label_name == "vec2")       return MaterialPropertyDisplayType::Vec2;
    if (property_label_name == "vec3")       return MaterialPropertyDisplayType::Vec3;
    if (property_label_name == "vec4")       return MaterialPropertyDisplayType::Vec4;
    if (property_label_name == "mat2")       return MaterialPropertyDisplayType::Mat2;
    if (property_label_name == "mat3")       return MaterialPropertyDisplayType::Mat3;
    if (property_label_name == "mat4")       return MaterialPropertyDisplayType::Mat4;
    if (property_label_name == "transform3") return MaterialPropertyDisplayType::Transform3;
    if (property_label_name == "transform4") return MaterialPropertyDisplayType::Tranform4;
    if (property_label_name == "color3")     return MaterialPropertyDisplayType::Color3;
    if (property_label_name == "color4")     return MaterialPropertyDisplayType::Color4;
    if (property_label_name == "channels")   return MaterialPropertyDisplayType::Channels;
    if (property_label_name == "texture")    return MaterialPropertyDisplayType::Texture;
    if (property_label_name == "cubemap")    return MaterialPropertyDisplayType::Cubemap;

    return MaterialPropertyDisplayType::Default;
}

/**
 * Asset definition for a material resource, which loads/saves data using json files.
 */
class MaterialAsset : public Asset
{
public:
    MaterialAsset() = default;
    MaterialAsset(const std::string& path, const std::string& file_name);      // loads the JSON
    MaterialAsset(const MaterialAsset& other);
    ~MaterialAsset() override = default;

    void load_from_file(const std::string& path);
    void save_to_file() const;

    // Read-only views consumed by RendererAdapter::make_material_desc
    const std::string& get_shader_name() const { return m_shader_name; }
    const MaterialUniforms& get_uniforms() const { return m_uniforms; }
    const std::unordered_map<TextureSlotType, std::string>& get_textures() const { return m_textures; }
    const std::vector<MaterialProperty>& get_properties() const { return m_properties; }
    bool is_default() const { return m_is_default; }

    // Setters
    void set_bool(const std::string& key_name, const bool value)          { m_uniforms.flag_uniforms[key_name] = value; }
    void set_uint(const std::string& key_name, const unsigned int value)  { m_uniforms.uint_uniforms[key_name] = value; }
    void set_int(const std::string& key_name, const int value)            { m_uniforms.int_uniforms[key_name] = value; }
    void set_float(const std::string& key_name, const float value)        { m_uniforms.float_uniforms[key_name] = value; }
    void set_vec2(const std::string& key_name, const glm::vec2& value)    { m_uniforms.vec2_uniforms[key_name] = value; }
    void set_vec3(const std::string& key_name, const glm::vec3& value)    { m_uniforms.vec3_uniforms[key_name] = value; }
    void set_vec4(const std::string& key_name, const glm::vec4& value)    { m_uniforms.vec4_uniforms[key_name] = value; }
    void set_mat2(const std::string& key_name, const glm::mat2& value)    { m_uniforms.mat2_uniforms[key_name] = value; }
    void set_mat3(const std::string& key_name, const glm::mat3& value)    { m_uniforms.mat3_uniforms[key_name] = value; }
    void set_mat4(const std::string& key_name, const glm::mat4& value)    { m_uniforms.mat4_uniforms[key_name] = value; }

    // Getters
    bool get_bool(const std::string& key_name)          { return m_uniforms.flag_uniforms[key_name]; }
    unsigned int get_uint(const std::string& key_name)  { return m_uniforms.uint_uniforms[key_name]; }
    int get_int(const std::string& key_name)            { return m_uniforms.int_uniforms[key_name]; }
    float get_float(const std::string& key_name)        { return m_uniforms.float_uniforms[key_name]; }
    glm::vec2 get_vec2(const std::string& key_name)     { return m_uniforms.vec2_uniforms[key_name]; }
    glm::vec3 get_vec3(const std::string& key_name)     { return m_uniforms.vec3_uniforms[key_name]; }
    glm::vec4 get_vec4(const std::string& key_name)     { return m_uniforms.vec4_uniforms[key_name]; }
    glm::mat2 get_mat2(const std::string& key_name)     { return m_uniforms.mat2_uniforms[key_name]; }
    glm::mat3 get_mat3(const std::string& key_name)     { return m_uniforms.mat3_uniforms[key_name]; }
    glm::mat4 get_mat4(const std::string& key_name)     { return m_uniforms.mat4_uniforms[key_name]; }
    bool has_uniform(const std::string& key_name) const;

    // Textures by slot
    bool has_texture_of_type(const TextureSlotType slot) const { return m_textures.contains(slot); }
    std::string get_texture_by_type(const TextureSlotType slot) { return m_textures[slot]; };
    void set_texture_by_type(TextureSlotType slot, const std::string& texture_name);
    void remove_texture_by_type(TextureSlotType slot);

private:
    std::string m_shader_name; // resolved to a Shader by the Renderer
    bool m_is_default = true;
    MaterialUniforms m_uniforms;
    std::vector<MaterialProperty> m_properties; // ordered and drives the editor UI and JSON write order
    std::unordered_map<TextureSlotType, std::string> m_textures;
};