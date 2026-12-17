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

#include "shader.h"

#include <filesystem>
#include <iostream>
#include <regex>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Common/logger.h"

using namespace std;

namespace
{
    GLenum to_gl(const ShaderStage stage)
    {
        switch (stage)
        {
            case ShaderStage::Vertex:      return GL_VERTEX_SHADER;
            case ShaderStage::Geometry:    return GL_GEOMETRY_SHADER;
            case ShaderStage::Fragment:    return GL_FRAGMENT_SHADER;
            case ShaderStage::Compute:     return GL_COMPUTE_SHADER;
            case ShaderStage::TessControl: return GL_TESS_CONTROL_SHADER;
            case ShaderStage::TessEval:    return GL_TESS_EVALUATION_SHADER;
        }
        return GL_VERTEX_SHADER; // unreachable for valid enums
    }

    
    const char* stage_ext(const GLenum stage)
    {
        switch (stage)
        {
            case GL_VERTEX_SHADER:          return ".vert";
            case GL_GEOMETRY_SHADER:        return ".geom";
            case GL_FRAGMENT_SHADER:        return ".frag";
            case GL_COMPUTE_SHADER:         return ".comp";
            case GL_TESS_CONTROL_SHADER:    return ".tesc";
            case GL_TESS_EVALUATION_SHADER: return ".tese";
            default:                        return ".glsl"; // mostly for the helper files
        }
    }

    bool check_compile_errors(unsigned int shader_id, const string& shader_type, const string& shader_name)
    {
        GLint success = GL_FALSE;
        GLint log_length = 0;

        if (shader_type != "PROGRAM")
        {
            glGetShaderiv(shader_id, GL_COMPILE_STATUS, &success);
            if (!success)
            {
                glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);
                
                string info_log(log_length, '\0');
                glGetShaderInfoLog(shader_id, log_length, nullptr, info_log.data());

                GLint actual_type = 0;
                glGetShaderiv(shader_id, GL_SHADER_TYPE, &actual_type);
                string stage_str = "UNKNOWN";
                if      (actual_type == GL_VERTEX_SHADER)   stage_str = "VERTEX";
                else if (actual_type == GL_FRAGMENT_SHADER) stage_str = "FRAGMENT";
                else if (actual_type == GL_GEOMETRY_SHADER) stage_str = "GEOMETRY";
                else if (actual_type == GL_COMPUTE_SHADER)  stage_str = "COMPUTE";

                B3D_LOG_ERROR("[%s] (%s SHADER) Compilation failed:\n%s", shader_name.c_str(), stage_str.c_str(), info_log.c_str());
            }
        }
        else
        {
            glGetProgramiv(shader_id, GL_LINK_STATUS, &success);
            if (!success)
            {
                glGetProgramiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);
                
                string info_log(log_length, '\0');
                glGetProgramInfoLog(shader_id, log_length, nullptr, info_log.data());

                B3D_LOG_ERROR("[%s] (PROGRAM) Linking failed:\n%s", shader_name.c_str(), info_log.c_str());
            }
        }

        // Returns true if there WAS an error (success == 0), maintaining standard boolean validation flow
        return success == GL_FALSE;
    }

    GLint get_uniform_location_checked(const GLuint program_id, const string& uniform_name, const string& shader_name)
    {
        const GLint location = glGetUniformLocation(program_id, uniform_name.c_str());
        if (location == -1)
        {
           //B3D_LOG_WARNING("Uniform '%s' not found (wrong shader program, optimized out, or typo'd uniform name) in shader %s with ID %u.", uniform_name.c_str(), shader_name.c_str(), program_id);
        }
        return location;
    }
}

// ============================================================================
// Lifetime
// ============================================================================

Shader::Shader(const ShaderDescriptor& desc) : RenderResource(desc.name, desc.source_id)
{
    build(desc);
}
Shader::~Shader()
{
    if (m_program_id != 0)
    {
        glDeleteProgram(m_program_id); // Free on hot-swap, failed-build discard, and/or shutdown
    }
    B3D_LOG_INFO("Shader %s has been deleted.", get_object_name().c_str());
}

void Shader::build(const ShaderDescriptor& desc)
{
    bool any_error = false;

    m_program_id = glCreateProgram();

    vector<GLuint> shader_stage_ids;
    shader_stage_ids.reserve(desc.stages.size());

    for (const auto& [stage, stage_source] : desc.stages)
    {
        // Empty text means the Asset module failed to read the file (it already logged why)
        if (stage_source.source.empty())
        {
            B3D_LOG_ERROR("[%s] %s has no source text (path: %s).", get_object_name().c_str(), stage_ext(to_gl(stage)), stage_source.path.c_str());
            any_error = true;
            continue;
        }

        const GLenum gl_stage = to_gl(stage);
        const char* source_text = stage_source.source.c_str();

        const GLuint stage_id = glCreateShader(gl_stage);
        glShaderSource(stage_id, 1, &source_text, nullptr);
        glCompileShader(stage_id);

        any_error |= check_compile_errors(stage_id, stage_ext(gl_stage), get_object_name());

        glAttachShader(m_program_id, stage_id);
        shader_stage_ids.push_back(stage_id);

        m_has_compute |= (stage == ShaderStage::Compute);
    }

    glLinkProgram(m_program_id);
    any_error |= check_compile_errors(m_program_id, "PROGRAM", get_object_name());

    // Stage objects are no longer needed after linking
    for (const GLuint stage_id : shader_stage_ids)
    {
        glDetachShader(m_program_id, stage_id);
        glDeleteShader(stage_id);
    }

    glObjectLabel(GL_PROGRAM, m_program_id, -1, get_object_name().c_str());   // shows up by name in RenderDoc

    m_compiled = !any_error;

    if (m_compiled)
    {
        B3D_LOG_INFO("Shader '%s' (program %u) compiled.", get_object_name().c_str(), m_program_id);
    }
    else
    {
        B3D_LOG_ERROR("Shader '%s' failed. See above.", get_object_name().c_str());
    }
}

// ============================================================================
// Use / dispatch
// ============================================================================

void Shader::use() const
{
    glUseProgram(m_program_id);
}

void Shader::unuse() const
{
    glUseProgram(0);
}

void Shader::dispatch_compute(const GLuint work_group_local_size_x, const GLuint work_group_local_size_y, const GLuint work_group_local_size_z) const
{
    if (m_has_compute)
    {
        glDispatchCompute(work_group_local_size_x, work_group_local_size_y, work_group_local_size_z);
    }
}

void Shader::dispatch_compute_1d(const GLuint total, const GLuint work_group_local_size_x) const
{
    if (m_has_compute)
    {
        const GLuint group_count = (total + work_group_local_size_x - 1) / work_group_local_size_x;
        glDispatchCompute(group_count, 1, 1);
    }
}

// ============================================================================
// Uniforms
// ============================================================================

void Shader::set_bool(const string& name, bool value) const
{
    glUniform1i(get_uniform_location_checked(m_program_id, name, get_object_name()), static_cast<int>(value));
}

void Shader::set_uint(const string& name, unsigned int value) const
{
    glUniform1ui(get_uniform_location_checked(m_program_id, name, get_object_name()), value);
}

void Shader::set_int(const string& name, int value) const
{
    glUniform1i(get_uniform_location_checked(m_program_id, name, get_object_name()), value);
}

void Shader::set_float(const string& name, GLfloat value) const
{
    glUniform1f(get_uniform_location_checked(m_program_id, name, get_object_name()), value);
}

void Shader::set_vec2(const string& name, const glm::vec2& value) const
{
    glUniform2fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, &value[0]);
}

void Shader::set_vec2(const string& name, float x, float y) const
{
    glUniform2f(get_uniform_location_checked(m_program_id, name, get_object_name()), x, y);
}

void Shader::set_vec3(const string& name, const glm::vec3& value) const
{
    glUniform3fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, &value[0]);
}

void Shader::set_vec3(const string& name, float x, float y, float z) const
{
    glUniform3f(get_uniform_location_checked(m_program_id, name, get_object_name()), x, y, z);
}

void Shader::set_vec4(const string& name, const glm::vec4& value) const
{
    glUniform4fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, &value[0]);
}

void Shader::set_vec4(const string& name, float x, float y, float z, float w) const
{
    glUniform4f(get_uniform_location_checked(m_program_id, name, get_object_name()), x, y, z, w);
}

void Shader::set_mat2(const string& name, const glm::mat2& mat) const
{
    glUniformMatrix2fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::set_mat3(const string& name, const glm::mat3& mat) const
{
    glUniformMatrix3fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::set_mat4(const string& name, const glm::mat4& mat) const
{
    glUniformMatrix4fv(get_uniform_location_checked(m_program_id, name, get_object_name()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::set_float_array(const string& name, const float* values, const GLsizei count) const
{
    glUniform1fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, values);
}

void Shader::set_int_array(const string& name, const int* values, const GLsizei count) const
{
    glUniform1iv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, values);
}

void Shader::set_vec2_array(const string& name, const glm::vec2* values, const GLsizei count) const
{
    glUniform2fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, glm::value_ptr(values[0]));
}

void Shader::set_vec3_array(const string& name, const glm::vec3* values, const GLsizei count) const
{
    glUniform3fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, glm::value_ptr(values[0]));
}

void Shader::set_vec4_array(const string& name, const glm::vec4* values, const GLsizei count) const
{
    glUniform4fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, glm::value_ptr(values[0]));
}

void Shader::set_mat3_array(const string& name, const glm::mat3* values, const GLsizei count) const
{
    glUniformMatrix3fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, GL_FALSE, glm::value_ptr(values[0]));
}

void Shader::set_mat4_array(const string& name, const glm::mat4* values, const GLsizei count) const
{
    glUniformMatrix4fv(get_uniform_location_checked(m_program_id, name, get_object_name()), count, GL_FALSE, glm::value_ptr(values[0]));
}