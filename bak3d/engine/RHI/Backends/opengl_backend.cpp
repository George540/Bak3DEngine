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

#include "opengl_backend.h"

#include <glad.h>
#include <GLFW/glfw3.h>

#include <cstdint>
#include <string>

#include "Common/logger.h"

namespace
{
    #ifdef _DEBUG
    constexpr bool IS_OPENGL_DEBUG_VERBOSE = false;
    #endif

    void initialize_debug_output()
    {
    #ifdef _DEBUG
        if (!IS_OPENGL_DEBUG_VERBOSE)
        {
            return;
        }

        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback([](GLenum, GLenum type, GLuint id, GLenum severity,
                                  GLsizei, const GLchar* message, const void*)
        {
            if (severity == GL_DEBUG_SEVERITY_LOW || severity == GL_DEBUG_SEVERITY_MEDIUM)
            {
                B3D_LOG_WARNING("[GL WARNING] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
            }
            else if (severity == GL_DEBUG_SEVERITY_HIGH)
            {
                B3D_LOG_ERROR("[GL ERROR] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
            }
            else if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
            {
                B3D_LOG_INFO("[GL LOG] type=0x%x id=%u severity=0x%x: %s", type, id, severity, message);
            }
        }, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    #endif
    }

    GLenum to_gl_target(const RHIBufferTarget target)
    {
        switch (target)
        {
        case RHIBufferTarget::Vertex: return GL_ARRAY_BUFFER;
        case RHIBufferTarget::Index: return GL_ELEMENT_ARRAY_BUFFER;
        case RHIBufferTarget::Uniform: return GL_UNIFORM_BUFFER;
        case RHIBufferTarget::Storage: return GL_SHADER_STORAGE_BUFFER;
        case RHIBufferTarget::AtomicCounter: return GL_ATOMIC_COUNTER_BUFFER;
        case RHIBufferTarget::DrawIndirect: return GL_DRAW_INDIRECT_BUFFER;
        case RHIBufferTarget::DispatchIndirect: return GL_DISPATCH_INDIRECT_BUFFER;
        }
        return GL_ARRAY_BUFFER;
    }

    GLenum to_gl_usage(const RHIBufferUsage usage)
    {
        switch (usage)
        {
        case RHIBufferUsage::Static: return GL_STATIC_DRAW;
        case RHIBufferUsage::Dynamic: return GL_DYNAMIC_DRAW;
        case RHIBufferUsage::Stream: return GL_STREAM_DRAW;
        }
        return GL_STATIC_DRAW;
    }

    GLuint to_gl_handle(const std::uint64_t handle)
    {
        return static_cast<GLuint>(handle);
    }

    GLenum to_gl_texture_target(const RHITextureDimension dimension)
    {
        return dimension == RHITextureDimension::Cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
    }

    void to_gl_texture_format(const RHITextureFormat format, GLint& internal_format, GLenum& pixel_format)
    {
        switch (format)
        {
        case RHITextureFormat::R8: internal_format = GL_R8; pixel_format = GL_RED; break;
        case RHITextureFormat::RGB8: internal_format = GL_RGB8; pixel_format = GL_RGB; break;
        case RHITextureFormat::RGBA8: internal_format = GL_RGBA8; pixel_format = GL_RGBA; break;
        }
    }

    GLenum to_gl_address_mode(const RHIAddressMode mode)
    {
        switch (mode)
        {
        case RHIAddressMode::Repeat: return GL_REPEAT;
        case RHIAddressMode::ClampToEdge: return GL_CLAMP_TO_EDGE;
        case RHIAddressMode::ClampToBorder: return GL_CLAMP_TO_BORDER;
        }
        return GL_REPEAT;
    }

    GLenum to_gl_filter(const RHIFilter filter)
    {
        return filter == RHIFilter::Nearest ? GL_NEAREST : GL_LINEAR;
    }

    GLenum to_gl_min_filter(const RHISamplerDescriptor& desc)
    {
        if (desc.mipmap_mode == RHIMipmapMode::None)
        {
            return to_gl_filter(desc.min_filter);
        }

        const GLenum base = to_gl_filter(desc.min_filter);
        if (desc.mipmap_mode == RHIMipmapMode::Nearest)
        {
            return base == GL_NEAREST ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_NEAREST;
        }
        return base == GL_NEAREST ? GL_NEAREST_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_LINEAR;
    }

    GLenum to_gl_shader_stage(const RHIShaderStage stage)
    {
        switch (stage)
        {
            case RHIShaderStage::Vertex: return GL_VERTEX_SHADER;
            case RHIShaderStage::Geometry: return GL_GEOMETRY_SHADER;
            case RHIShaderStage::Fragment: return GL_FRAGMENT_SHADER;
            case RHIShaderStage::Compute: return GL_COMPUTE_SHADER;
            case RHIShaderStage::TessControl: return GL_TESS_CONTROL_SHADER;
            case RHIShaderStage::TessEval: return GL_TESS_EVALUATION_SHADER;
            case RHIShaderStage::Count: break;
        }
        return 0;
    }

    GLenum to_gl_depth_compare(const RHIDepthCompare compare)
    {
        switch (compare)
        {
            case RHIDepthCompare::Never: return GL_NEVER;
            case RHIDepthCompare::Less: return GL_LESS;
            case RHIDepthCompare::Equal: return GL_EQUAL;
            case RHIDepthCompare::LessEqual: return GL_LEQUAL;
            case RHIDepthCompare::Greater: return GL_GREATER;
            case RHIDepthCompare::NotEqual: return GL_NOTEQUAL;
            case RHIDepthCompare::GreaterEqual: return GL_GEQUAL;
            case RHIDepthCompare::Always: return GL_ALWAYS;
        }
        return GL_LESS;
    }

    GLenum to_gl_topology(const RHITopology topology)
    {
        switch (topology)
        {
            case RHITopology::Triangles: return GL_TRIANGLES;
            case RHITopology::Lines: return GL_LINES;
            case RHITopology::Points: return GL_POINTS;
            case RHITopology::TriangleStrip: return GL_TRIANGLE_STRIP;
            case RHITopology::LineStrip: return GL_LINE_STRIP;
        }
        return GL_TRIANGLES;
    }

    GLenum to_gl_index_type(const RHIIndexType type)
    {
        return type == RHIIndexType::UInt16 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT;
    }

    std::size_t index_type_size(const RHIIndexType type)
    {
        return type == RHIIndexType::UInt16 ? sizeof(std::uint16_t) : sizeof(std::uint32_t);
    }
}

bool OpenGLBackend::initialize(GLFWwindow* window)
{
    if (!window)
    {
        B3D_LOG_ERROR("OpenGL backend requires a valid window with a current context.");
        return false;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        B3D_LOG_ERROR("Failed to initialize GLAD.");
        return false;
    }
    RHIBackend::set_active(this);

    initialize_debug_output();
    glGetError(); // Clear any context-setup error before normal rendering.

    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    m_capabilities.device_name = renderer ? renderer : "Unknown OpenGL device";
    glGetIntegerv(GL_MAJOR_VERSION, &m_capabilities.api_major);
    glGetIntegerv(GL_MINOR_VERSION, &m_capabilities.api_minor);

    B3D_LOG_INFO("OpenGL backend: %s (%s)", m_capabilities.device_name.c_str(), version ? version : "unknown version");

    for (int index = 0; index < 3; ++index)
    {
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, index, &m_capabilities.max_compute_work_group_count[index]);
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, index, &m_capabilities.max_compute_work_group_size[index]);
    }

    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &m_capabilities.max_compute_work_group_invocations);
    glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_VERTICES, &m_capabilities.max_geometry_output_vertices);
    glGetIntegerv(GL_MAX_GEOMETRY_OUTPUT_COMPONENTS, &m_capabilities.max_geometry_output_components);
    glGetIntegerv(GL_MAX_GEOMETRY_SHADER_INVOCATIONS, &m_capabilities.max_geometry_shader_invocations);

    return true;
}

void OpenGLBackend::shutdown()
{
    RHIBackend::set_active(nullptr);
    m_capabilities = {};
}

std::uint64_t OpenGLBackend::create_buffer(const RHIBufferTarget target, const std::size_t size, const void* data, const RHIBufferUsage usage, const char* debug_name)
{
    GLuint handle = 0;
    glGenBuffers(1, &handle);

    const GLenum gl_target = to_gl_target(target);
    glBindBuffer(gl_target, handle);
    glBufferData(gl_target, static_cast<GLsizeiptr>(size), data, to_gl_usage(usage));

    if (debug_name && *debug_name)
    {
        glObjectLabel(GL_BUFFER, handle, -1, debug_name);
    }

    return handle;
}

void OpenGLBackend::destroy_buffer(const std::uint64_t handle)
{
    const GLuint gl_handle = to_gl_handle(handle);
    if (gl_handle != 0)
    {
        glDeleteBuffers(1, &gl_handle);
    }
}

void OpenGLBackend::bind_buffer(const std::uint64_t handle, const RHIBufferTarget target)
{
    glBindBuffer(to_gl_target(target), to_gl_handle(handle));
}

void OpenGLBackend::unbind_buffer(const RHIBufferTarget target)
{
    glBindBuffer(to_gl_target(target), 0);
}

void OpenGLBackend::replace_buffer(const std::uint64_t handle, const RHIBufferTarget target, const std::size_t size, const void* data, const RHIBufferUsage usage)
{
    const GLenum gl_target = to_gl_target(target);
    glBindBuffer(gl_target, to_gl_handle(handle));
    glBufferData(gl_target, static_cast<GLsizeiptr>(size), data, to_gl_usage(usage));
}

void OpenGLBackend::update_buffer(const std::uint64_t handle, const RHIBufferTarget target, const std::size_t offset, const std::size_t size, const void* data)
{
    const GLenum gl_target = to_gl_target(target);
    glBindBuffer(gl_target, to_gl_handle(handle));
    glBufferSubData(gl_target, static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(size), data);
}

void OpenGLBackend::bind_buffer_at(const std::uint64_t handle, const RHIBufferTarget target, const std::uint32_t binding)
{
    glBindBufferBase(to_gl_target(target), binding, to_gl_handle(handle));
}

void OpenGLBackend::clear_storage_buffer(const std::uint64_t handle)
{
    constexpr GLuint zero = 0;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, to_gl_handle(handle));
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
}

bool OpenGLBackend::write_atomic_counter(const std::uint64_t handle, const std::uint32_t value)
{
    glBindBuffer(GL_ATOMIC_COUNTER_BUFFER, to_gl_handle(handle));
  
    auto* pointer = static_cast<GLuint*>(glMapBufferRange(GL_ATOMIC_COUNTER_BUFFER, 0, sizeof(value), GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT));
    if (!pointer)
    {
        return false;
    }
    *pointer = value;

    return glUnmapBuffer(GL_ATOMIC_COUNTER_BUFFER) == GL_TRUE;
}

bool OpenGLBackend::read_atomic_counter(const std::uint64_t handle, std::uint32_t& value)
{
    glBindBuffer(GL_ATOMIC_COUNTER_BUFFER, to_gl_handle(handle));

    const auto* pointer = static_cast<const GLuint*>(glMapBufferRange(GL_ATOMIC_COUNTER_BUFFER, 0, sizeof(value), GL_MAP_READ_BIT));
    if (!pointer)
    {
        return false;
    }

    value = *pointer;
    return glUnmapBuffer(GL_ATOMIC_COUNTER_BUFFER) == GL_TRUE;
}

void OpenGLBackend::insert_barrier(const RHIBarrier barrier)
{
    if (barrier == RHIBarrier::StorageBuffer)
    {
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    }
}

std::uint64_t OpenGLBackend::create_texture(const RHITextureDescriptor& desc)
{
    GLint internal_format = 0;
    GLenum pixel_format = GL_RGBA;
    to_gl_texture_format(desc.format, internal_format, pixel_format);
    const GLenum target = to_gl_texture_target(desc.dimension);
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(target, texture);

    GLint previous_unpack_alignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (desc.dimension == RHITextureDimension::Cube)
    {
        for (GLuint face = 0; face < 6; ++face)
        {
            if (!desc.cube_faces[face])
            {
                glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);
                glBindTexture(target, 0);
                glDeleteTextures(1, &texture);
                return 0;
            }
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, internal_format,
                static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0,
                pixel_format, GL_UNSIGNED_BYTE, desc.cube_faces[face]);
        }
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }
    else if (desc.data)
    {
        glTexImage2D(target, 0, internal_format, static_cast<GLsizei>(desc.width),
            static_cast<GLsizei>(desc.height), 0, pixel_format, GL_UNSIGNED_BYTE, desc.data);
    }
    else
    {
        glTexImage2D(target, 0, internal_format, static_cast<GLsizei>(desc.width),
            static_cast<GLsizei>(desc.height), 0, pixel_format, GL_UNSIGNED_BYTE, nullptr);
    }
    if (desc.generate_mipmaps) glGenerateMipmap(target);
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);
    if (desc.debug_name && *desc.debug_name) glObjectLabel(GL_TEXTURE, texture, -1, desc.debug_name);
    glBindTexture(target, 0);
    return texture;
}

void OpenGLBackend::destroy_texture(const std::uint64_t handle)
{
    const GLuint texture = to_gl_handle(handle);
    if (texture) glDeleteTextures(1, &texture);
}

void OpenGLBackend::bind_texture(const std::uint64_t handle, const RHITextureDimension dimension, const std::uint32_t slot)
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(to_gl_texture_target(dimension), to_gl_handle(handle));
}

void OpenGLBackend::unbind_texture(const RHITextureDimension dimension, const std::uint32_t slot)
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(to_gl_texture_target(dimension), 0);
}

std::uint64_t OpenGLBackend::create_sampler(const RHISamplerDescriptor& desc, const char* debug_name)
{
    GLuint sampler = 0;
    glGenSamplers(1, &sampler);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, static_cast<GLint>(to_gl_address_mode(desc.address_u)));
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, static_cast<GLint>(to_gl_address_mode(desc.address_v)));
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_R, static_cast<GLint>(to_gl_address_mode(desc.address_w)));
    glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(to_gl_min_filter(desc)));
    glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(to_gl_filter(desc.mag_filter)));
    if (debug_name && *debug_name) glObjectLabel(GL_SAMPLER, sampler, -1, debug_name);
    return sampler;
}

void OpenGLBackend::destroy_sampler(const std::uint64_t handle)
{
    const GLuint sampler = to_gl_handle(handle);
    if (sampler) glDeleteSamplers(1, &sampler);
}

void OpenGLBackend::bind_sampler(const std::uint64_t handle, const std::uint32_t slot)
{
    glBindSampler(slot, to_gl_handle(handle));
}

std::uint64_t OpenGLBackend::create_shader_module(const RHIShaderStage stage, const char* source, const char* debug_name)
{
    const GLenum gl_stage = to_gl_shader_stage(stage);
    if (!gl_stage || !source)
    {
        return 0;
    }

    const GLuint shader = glCreateShader(gl_stage);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (compiled != GL_TRUE)
    {
        GLint log_length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
        std::string log(static_cast<std::size_t>(log_length), '\0');
        glGetShaderInfoLog(shader, log_length, nullptr, log.data());
        B3D_LOG_ERROR("Shader module '%s' failed to compile:\n%s", debug_name ? debug_name : "unnamed", log.c_str());
        glDeleteShader(shader);
        return 0;
    }
    
    if (debug_name && *debug_name)
    {
        glObjectLabel(GL_SHADER, shader, -1, debug_name);
    }

    return shader;
}

void OpenGLBackend::destroy_shader_module(const std::uint64_t handle)
{
    if (const GLuint shader = to_gl_handle(handle))
    {
        glDeleteShader(shader);
    }
}

std::uint64_t OpenGLBackend::create_pipeline(const RHIPipelineDescriptor& desc)
{
    bool has_compute = false;
    bool has_vertex = false;
    bool has_fragment = false;

    for (std::size_t index = 0; index < desc.shader_modules.size(); ++index)
    {
        const auto handle = desc.shader_modules[index];
        has_compute |= index == static_cast<std::size_t>(RHIShaderStage::Compute) && handle != 0;
        has_vertex |= index == static_cast<std::size_t>(RHIShaderStage::Vertex) && handle != 0;
        has_fragment |= index == static_cast<std::size_t>(RHIShaderStage::Fragment) && handle != 0;
    }
    if ((desc.type == RHIPipelineType::Compute && !has_compute)
        || (desc.type == RHIPipelineType::Graphics && (!has_vertex || !has_fragment)))
    {
        B3D_LOG_ERROR("Pipeline '%s' is missing required shader stages.", desc.debug_name.empty() ? "unnamed" : desc.debug_name.c_str());
        return 0;
    }

    const GLuint program = glCreateProgram();
    for (const auto shader : desc.shader_modules)
    {
        if (shader)
        {
            glAttachShader(program, to_gl_handle(shader));
        }
    }

    glLinkProgram(program);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    if (linked != GL_TRUE)
    {
        GLint log_length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
        std::string log(static_cast<std::size_t>(log_length), '\0');
        glGetProgramInfoLog(program, log_length, nullptr, log.data());
        B3D_LOG_ERROR("Pipeline '%s' failed to link:\n%s", desc.debug_name.empty() ? "unnamed" : desc.debug_name.c_str(), log.c_str());
        glDeleteProgram(program);
        return 0;
    }
    for (const auto shader : desc.shader_modules)
    {
        if (shader)
        {
            glDetachShader(program, to_gl_handle(shader));
        }
    }

    if (!desc.debug_name.empty())
    {
        glObjectLabel(GL_PROGRAM, program, -1, desc.debug_name.c_str());
    }

    return program;
}

void OpenGLBackend::destroy_pipeline(const std::uint64_t handle)
{
    if (const GLuint program = to_gl_handle(handle))
    {
        glDeleteProgram(program);
    }
}

void OpenGLBackend::bind_pipeline(const std::uint64_t handle, const RHIPipelineDescriptor& desc)
{
    glUseProgram(to_gl_handle(handle));

    if (desc.type == RHIPipelineType::Compute)
    {
        return;
    }
    if (desc.depth_test)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }

    glDepthMask(desc.depth_write ? GL_TRUE : GL_FALSE);
    glDepthFunc(to_gl_depth_compare(desc.depth_compare));

    if (desc.cull_mode == RHICullMode::None)
    {
        glDisable(GL_CULL_FACE);
    }
    else
    {
        glEnable(GL_CULL_FACE);
        glCullFace(desc.cull_mode == RHICullMode::Front ? GL_FRONT : GL_BACK);
    }

    switch (desc.blend_mode)
    {
        case RHIBlendMode::Disabled:
            glDisable(GL_BLEND);
            break;
        case RHIBlendMode::Alpha:
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case RHIBlendMode::Additive:
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            break;
    }
}

void OpenGLBackend::set_uniform(const std::uint64_t pipeline, const char* name, const RHIUniformType type, const void* data, const std::uint32_t count)
{
    const GLuint program = to_gl_handle(pipeline);
    const GLint location = glGetUniformLocation(program, name);

    if (location < 0)
    {
        return; // Uniform may be optimized out for this program if it does not exist.
    }
    switch (type)
    {
        case RHIUniformType::Bool:
            glProgramUniform1iv(program, location, count, static_cast<const GLint*>(data)); break;
        case RHIUniformType::Int:
            glProgramUniform1iv(program, location, count, static_cast<const GLint*>(data)); break;
        case RHIUniformType::UInt:
            glProgramUniform1uiv(program, location, count, static_cast<const GLuint*>(data)); break;
        case RHIUniformType::Float:
            glProgramUniform1fv(program, location, count, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Vec2:
            glProgramUniform2fv(program, location, count, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Vec3:
            glProgramUniform3fv(program, location, count, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Vec4:
            glProgramUniform4fv(program, location, count, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Mat2:
            glProgramUniformMatrix2fv(program, location, count, GL_FALSE, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Mat3:
            glProgramUniformMatrix3fv(program, location, count, GL_FALSE, static_cast<const GLfloat*>(data)); break;
        case RHIUniformType::Mat4:
            glProgramUniformMatrix4fv(program, location, count, GL_FALSE, static_cast<const GLfloat*>(data)); break;
    }
}

void OpenGLBackend::begin_render_pass(const RHIRenderPassDescriptor& render_pass_descriptor)
{
    glBindFramebuffer(GL_FRAMEBUFFER, to_gl_handle(render_pass_descriptor.render_target));

    if (render_pass_descriptor.width && render_pass_descriptor.height)
    {
        glViewport(0, 0, static_cast<GLsizei>(render_pass_descriptor.width), static_cast<GLsizei>(render_pass_descriptor.height));
    }

    glDisable(GL_SCISSOR_TEST);

    if (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Color))
    {
        for (std::uint32_t index = 0; index < render_pass_descriptor.color_attachment_count; ++index)
        {
            glClearBufferfv(GL_COLOR, static_cast<GLint>(index), render_pass_descriptor.clear_color.data());
        }
    }
    if (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Depth))
    {
        glClearBufferfv(GL_DEPTH, 0, &render_pass_descriptor.clear_depth);
    }
    if (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Stencil))
    {
        const GLint stencil = static_cast<GLint>(render_pass_descriptor.clear_stencil);
        glClearBufferiv(GL_STENCIL, 0, &stencil);
    }
}

void OpenGLBackend::end_render_pass()
{
    // OpenGL has no explicit render-pass object. Restore scissor for the next pass.
    glDisable(GL_SCISSOR_TEST);
}

void OpenGLBackend::set_viewport(const RHIViewport& viewport)
{
    glViewport(static_cast<GLint>(viewport.x), static_cast<GLint>(viewport.y), static_cast<GLsizei>(viewport.width), static_cast<GLsizei>(viewport.height));
    glDepthRange(viewport.min_depth, viewport.max_depth);
}

void OpenGLBackend::set_scissor(const RHIScissor& scissor)
{
    glEnable(GL_SCISSOR_TEST);
    glScissor(scissor.x, scissor.y, static_cast<GLsizei>(scissor.width), static_cast<GLsizei>(scissor.height));
}

void OpenGLBackend::draw(const RHITopology topology, const std::uint32_t vertex_count, const std::uint32_t first_vertex, const std::uint32_t instance_count)
{
    glDrawArraysInstanced(to_gl_topology(topology), static_cast<GLint>(first_vertex), static_cast<GLsizei>(vertex_count), static_cast<GLsizei>(instance_count));
}

void OpenGLBackend::draw_indexed(const RHITopology topology, const RHIIndexType index_type, const std::uint32_t index_count, const std::uint32_t first_index, const std::int32_t base_vertex, const std::uint32_t instance_count)
{
    const auto byte_offset = static_cast<std::uintptr_t>(first_index) * index_type_size(index_type);
    glDrawElementsInstancedBaseVertex(to_gl_topology(topology), static_cast<GLsizei>(index_count), to_gl_index_type(index_type), reinterpret_cast<const void*>(byte_offset), static_cast<GLsizei>(instance_count), base_vertex);
}

void OpenGLBackend::draw_indirect(const RHITopology topology, const std::uint64_t argument_buffer, const bool indexed, const RHIIndexType index_type, const std::uint64_t byte_offset)
{
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, to_gl_handle(argument_buffer));

    const auto* offset = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(byte_offset));
    if (indexed)
    {
        glDrawElementsIndirect(to_gl_topology(topology), to_gl_index_type(index_type), offset);
    }
    else
    {
        glDrawArraysIndirect(to_gl_topology(topology), offset);
    }
}

void OpenGLBackend::draw_multi_indirect(const RHITopology topology, const std::uint64_t argument_buffer, const bool indexed, const RHIIndexType index_type, const std::uint32_t draw_count, const std::uint32_t stride)
{
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, to_gl_handle(argument_buffer));

    if (indexed)
    {
        glMultiDrawElementsIndirect(to_gl_topology(topology), to_gl_index_type(index_type), nullptr, static_cast<GLsizei>(draw_count), static_cast<GLsizei>(stride));
    }
    else
    {
        glMultiDrawArraysIndirect(to_gl_topology(topology), nullptr, static_cast<GLsizei>(draw_count), static_cast<GLsizei>(stride));
    }
}

void OpenGLBackend::dispatch(const std::uint32_t groups_x, const std::uint32_t groups_y, const std::uint32_t groups_z)
{
    glDispatchCompute(groups_x, groups_y, groups_z);
}

void OpenGLBackend::dispatch_indirect(const std::uint64_t argument_buffer, const std::uint64_t byte_offset)
{
    glBindBuffer(GL_DISPATCH_INDIRECT_BUFFER, to_gl_handle(argument_buffer));
    glDispatchComputeIndirect(static_cast<GLintptr>(byte_offset));
}

void OpenGLBackend::copy_buffer(const std::uint64_t source, const std::uint64_t destination, const std::uint64_t source_offset, const std::uint64_t destination_offset, const std::uint64_t size)
{
    glBindBuffer(GL_COPY_READ_BUFFER, to_gl_handle(source));
    glBindBuffer(GL_COPY_WRITE_BUFFER, to_gl_handle(destination));
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, static_cast<GLintptr>(source_offset), static_cast<GLintptr>(destination_offset), static_cast<GLsizeiptr>(size));
}

void OpenGLBackend::copy_texture(const std::uint64_t source, const std::uint64_t destination, const RHITextureDimension dimension, const std::uint32_t width, const std::uint32_t height)
{
    const GLenum target = to_gl_texture_target(dimension);
    const GLsizei depth = dimension == RHITextureDimension::Cube ? 6 : 1;
    glCopyImageSubData(to_gl_handle(source), target, 0, 0, 0, 0,
        to_gl_handle(destination), target, 0, 0, 0, 0,
        static_cast<GLsizei>(width), static_cast<GLsizei>(height), depth);
}
