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

#include "Common/resource_data.h"
#include "Renderer/renderer_resource.h"

class MaterialModule : public RenderResource
{
public:
    explicit MaterialModule(const MaterialDescriptor& material_descriptor);

    void update_from(const MaterialDescriptor& material_descriptor);

    void set_shader(const ShaderRef& shader) { m_shader = shader; }
    ShaderRef get_shader() const { return m_shader; }

    void apply();
    void bind_textures_cache();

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

    [[nodiscard]] bool get_flag(const std::string& key) const;
    [[nodiscard]] bool has_texture(TextureSlotType slot) const;

private:
    ShaderRef m_shader;
    MaterialUniforms m_uniforms;
    std::unordered_map<TextureSlotType, TextureRef> m_textures;
};