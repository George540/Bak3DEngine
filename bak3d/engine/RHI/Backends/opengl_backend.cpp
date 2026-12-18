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
