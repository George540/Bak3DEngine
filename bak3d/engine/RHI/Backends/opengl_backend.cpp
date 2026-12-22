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

#include <cstdint>
#include <algorithm>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>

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
        switch (dimension)
        {
        case RHITextureDimension::Texture2D: return GL_TEXTURE_2D;
        case RHITextureDimension::Texture2DMultisample: return GL_TEXTURE_2D_MULTISAMPLE;
        case RHITextureDimension::Cube: return GL_TEXTURE_CUBE_MAP;
        case RHITextureDimension::Texture2DArray: return GL_TEXTURE_2D_ARRAY;
        case RHITextureDimension::CubeArray: return GL_TEXTURE_CUBE_MAP_ARRAY;
        }
        return GL_TEXTURE_2D;
    }

    void to_gl_texture_format(const RHITextureFormat format, GLint& internal_format, GLenum& pixel_format)
    {
        switch (format)
        {
            case RHITextureFormat::Count: throw std::invalid_argument("Invalid texture format.");
            case RHITextureFormat::R8:
                internal_format = GL_R8;
                pixel_format = GL_RED;
                break;
            case RHITextureFormat::RGB8:
                internal_format = GL_RGB8;
                pixel_format = GL_RGB;
                break;
            case RHITextureFormat::RGBA8:
                internal_format = GL_RGBA8;
                pixel_format = GL_RGBA;
                break;
            case RHITextureFormat::R16F:
                internal_format = GL_R16F;
                pixel_format = GL_RED;
                break;
            case RHITextureFormat::RGBA16F:
                internal_format = GL_RGBA16F;
                pixel_format = GL_RGBA;
                break;
            case RHITextureFormat::RG16F:
                internal_format = GL_RG16F;
                pixel_format = GL_RG;
                break;
            case RHITextureFormat::R32F:
                internal_format = GL_R32F;
                pixel_format = GL_RED;
                break;
            case RHITextureFormat::RG32F:
                internal_format = GL_RG32F;
                pixel_format = GL_RG;
                break;
            case RHITextureFormat::RGBA32F:
                internal_format = GL_RGBA32F;
                pixel_format = GL_RGBA;
                break;
            case RHITextureFormat::SRGB8:
                internal_format = GL_SRGB8;
                pixel_format = GL_RGB;
                break;
            case RHITextureFormat::SRGBA8:
                internal_format = GL_SRGB8_ALPHA8;
                pixel_format = GL_RGBA;
                break;
        }
    }

    struct GLVertexFormat
    {
        GLint components;
        GLenum type;
        bool integer;
        bool normalized;
        std::uint32_t size;
    };

    GLVertexFormat to_gl_vertex_format(const RHIVertexFormat format)
    {
        switch (format)
        {
        case RHIVertexFormat::Float: return { 1, GL_FLOAT, false, false, 4 };
        case RHIVertexFormat::Float2: return { 2, GL_FLOAT, false, false, 8 };
        case RHIVertexFormat::Float3: return { 3, GL_FLOAT, false, false, 12 };
        case RHIVertexFormat::Float4: return { 4, GL_FLOAT, false, false, 16 };
        case RHIVertexFormat::Int: return { 1, GL_INT, true, false, 4 };
        case RHIVertexFormat::Int2: return { 2, GL_INT, true, false, 8 };
        case RHIVertexFormat::Int3: return { 3, GL_INT, true, false, 12 };
        case RHIVertexFormat::Int4: return { 4, GL_INT, true, false, 16 };
        case RHIVertexFormat::UInt: return { 1, GL_UNSIGNED_INT, true, false, 4 };
        case RHIVertexFormat::UInt2: return { 2, GL_UNSIGNED_INT, true, false, 8 };
        case RHIVertexFormat::UInt3: return { 3, GL_UNSIGNED_INT, true, false, 12 };
        case RHIVertexFormat::UInt4: return { 4, GL_UNSIGNED_INT, true, false, 16 };
        case RHIVertexFormat::UNorm8x4: return { 4, GL_UNSIGNED_BYTE, false, true, 4 };
        }
        throw std::invalid_argument("Invalid vertex format.");
    }

    GLenum to_gl_blend_factor(const RHIBlendFactor factor)
    {
        switch (factor)
        {
        case RHIBlendFactor::Zero: return GL_ZERO;
        case RHIBlendFactor::One: return GL_ONE;
        case RHIBlendFactor::SourceColor: return GL_SRC_COLOR;
        case RHIBlendFactor::OneMinusSourceColor: return GL_ONE_MINUS_SRC_COLOR;
        case RHIBlendFactor::DestinationColor: return GL_DST_COLOR;
        case RHIBlendFactor::OneMinusDestinationColor: return GL_ONE_MINUS_DST_COLOR;
        case RHIBlendFactor::SourceAlpha: return GL_SRC_ALPHA;
        case RHIBlendFactor::OneMinusSourceAlpha: return GL_ONE_MINUS_SRC_ALPHA;
        case RHIBlendFactor::DestinationAlpha: return GL_DST_ALPHA;
        case RHIBlendFactor::OneMinusDestinationAlpha: return GL_ONE_MINUS_DST_ALPHA;
        }
        throw std::invalid_argument("Invalid blend factor.");
    }

    GLenum to_gl_blend_operation(const RHIBlendOperation operation)
    {
        switch (operation)
        {
        case RHIBlendOperation::Add: return GL_FUNC_ADD;
        case RHIBlendOperation::Subtract: return GL_FUNC_SUBTRACT;
        case RHIBlendOperation::ReverseSubtract: return GL_FUNC_REVERSE_SUBTRACT;
        case RHIBlendOperation::Min: return GL_MIN;
        case RHIBlendOperation::Max: return GL_MAX;
        }
        throw std::invalid_argument("Invalid blend operation.");
    }

    GLenum to_gl_depth_compare(RHIDepthCompare compare);

    GLenum to_gl_stencil_operation(const RHIStencilOperation operation)
    {
        switch (operation)
        {
        case RHIStencilOperation::Keep: return GL_KEEP;
        case RHIStencilOperation::Zero: return GL_ZERO;
        case RHIStencilOperation::Replace: return GL_REPLACE;
        case RHIStencilOperation::IncrementClamp: return GL_INCR;
        case RHIStencilOperation::DecrementClamp: return GL_DECR;
        case RHIStencilOperation::Invert: return GL_INVERT;
        case RHIStencilOperation::IncrementWrap: return GL_INCR_WRAP;
        case RHIStencilOperation::DecrementWrap: return GL_DECR_WRAP;
        }
        throw std::invalid_argument("Invalid stencil operation.");
    }

    void apply_stencil_face(const GLenum face, const RHIStencilFace& state)
    {
        glStencilFuncSeparate(face, to_gl_depth_compare(state.compare), static_cast<GLint>(state.reference), state.read_mask);
        glStencilMaskSeparate(face, state.write_mask);
        glStencilOpSeparate(face, to_gl_stencil_operation(state.fail), to_gl_stencil_operation(state.depth_fail), to_gl_stencil_operation(state.pass));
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

    const char* shader_stage_name(const RHIShaderStage stage)
    {
        switch (stage)
        {
            case RHIShaderStage::Vertex:
                return "vertex";
            case RHIShaderStage::Geometry:
                return "geometry";
            case RHIShaderStage::Fragment:
                return "fragment";
            case RHIShaderStage::Compute:
                return "compute";
            case RHIShaderStage::TessControl:
                return "tessellation control";
            case RHIShaderStage::TessEval:
                return "tessellation evaluation";
            default:
                return "unknown";
        }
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

bool OpenGLBackend::initialize(const RHISurfaceDescriptor& surface)
{
    if (!surface.native_window || !surface.gl_context.make_current || !surface.gl_context.get_proc_address
        || !surface.gl_context.swap_buffers || !surface.gl_context.set_swap_interval)
    {
        B3D_LOG_ERROR("OpenGL backend requires a window and OpenGL context callbacks.");
        return false;
    }

    if (!surface.gl_context.make_current(surface.native_window)
        || !gladLoadGLLoader(surface.gl_context.get_proc_address))
    {
        B3D_LOG_ERROR("Failed to initialize GLAD.");
        return false;
    }
    m_surface = surface;

    initialize_debug_output();
    glGetError(); // Clear any context-setup error before normal rendering.

    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    m_capabilities.device_name = renderer ? renderer : "Unknown OpenGL device";
    glGetIntegerv(GL_MAJOR_VERSION, &m_capabilities.api_major);
    glGetIntegerv(GL_MINOR_VERSION, &m_capabilities.api_minor);

    if (m_capabilities.api_major < 4 || (m_capabilities.api_major == 4 && m_capabilities.api_minor < 3))
    {
        B3D_LOG_ERROR("The OpenGL RHI requires OpenGL 4.3 or newer.");
        m_surface = {};
        return false;
    }
    RHIBackend::set_active(this);
    m_capabilities.compute = true;
    m_capabilities.independent_blend = true;
    m_capabilities.shader_reflection = true;
    m_capabilities.gpu_fences = true;
    m_capabilities.wireframe = true;
    glGetIntegerv(GL_MAX_DRAW_BUFFERS, &m_capabilities.max_color_attachments);
    GLint max_framebuffer_attachments = 0;
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &max_framebuffer_attachments);
    m_capabilities.max_color_attachments = (std::min)(m_capabilities.max_color_attachments, max_framebuffer_attachments);
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &m_capabilities.max_vertex_attributes);
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &m_capabilities.max_texture_units);
    for (std::size_t i = 0; i < m_capabilities.texture_formats.size(); ++i)
    {
        GLint internal_format = 0, supported = GL_FALSE;
        GLenum pixel_format = GL_RGBA;
        to_gl_texture_format(static_cast<RHITextureFormat>(i), internal_format, pixel_format);
        glGetInternalformativ(GL_TEXTURE_2D, static_cast<GLenum>(internal_format), GL_INTERNALFORMAT_SUPPORTED, 1, &supported);
        m_capabilities.texture_formats[i] = supported == GL_TRUE;
    }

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
    drain_garbage();
    invalidate_state_cache();
    for (const auto& data : m_vertex_arrays | std::views::values)
    {
        const GLuint array = data.array;
        glDeleteVertexArrays(1, &array);
    }
    m_vertex_arrays.clear();
    m_bound_graphics_pipeline = 0;
    RHIBackend::set_active(nullptr);
    m_surface = {};
    m_swapchains.clear();
    m_capabilities = {};
}

void OpenGLBackend::invalidate_state_cache()
{
    m_cached_pipeline = 0;
    m_bound_graphics_pipeline = 0;
    m_cached_buffers.clear();
    m_cached_textures.clear();
    m_cached_samplers.clear();
}

std::uint64_t OpenGLBackend::create_fence()
{
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0)));
}

RHIFenceStatus OpenGLBackend::wait_fence(const std::uint64_t fence, const std::uint64_t timeout_ns)
{
    if (!fence)
    {
        return RHIFenceStatus::Failed;
    }

    const auto sync = reinterpret_cast<GLsync>(static_cast<std::uintptr_t>(fence));
    const GLenum result = glClientWaitSync(sync, GL_SYNC_FLUSH_COMMANDS_BIT, timeout_ns);

    if (result == GL_ALREADY_SIGNALED || result == GL_CONDITION_SATISFIED)
    {
        return RHIFenceStatus::Signaled;
    }

    return result == GL_TIMEOUT_EXPIRED ? RHIFenceStatus::Timeout : RHIFenceStatus::Failed;
}

void OpenGLBackend::destroy_fence(const std::uint64_t fence)
{
    if (fence)
    {
        glDeleteSync(reinterpret_cast<GLsync>(static_cast<std::uintptr_t>(fence)));
    }
}

void OpenGLBackend::wait_idle()
{
    glFinish();
}

std::vector<RHIBindingRequirement> OpenGLBackend::reflect_bindings(const std::uint64_t pipeline)
{
    const GLuint program = to_gl_handle(pipeline);
    std::vector<RHIBindingRequirement> result;

    auto add = [&](const RHIBindingType type, const GLint slot)
    {
        if (slot < 0)
        {
            return;
        }

        const auto index = static_cast<std::uint32_t>(slot);
        if (!std::ranges::any_of(result, [&](const auto& r) { return r.type == type && r.slot == index; }))
        {
            result.push_back( {.type = type, .slot = index, .required = true } );
        }
    };

    auto reflect_blocks = [&](const GLenum interface, const RHIBindingType type)
    {
        GLint count = 0;
        glGetProgramInterfaceiv(program, interface, GL_ACTIVE_RESOURCES, &count);
        const GLenum property = GL_BUFFER_BINDING;

        for (GLint i = 0; i < count; ++i)
        {
            GLint binding = 0;
            glGetProgramResourceiv(program, interface, static_cast<GLuint>(i), 1, &property, 1, nullptr, &binding);
            add(type, binding);
        }
    };

    reflect_blocks(GL_UNIFORM_BLOCK, RHIBindingType::UniformBuffer);
    reflect_blocks(GL_SHADER_STORAGE_BLOCK, RHIBindingType::StorageBuffer);
    reflect_blocks(GL_ATOMIC_COUNTER_BUFFER, RHIBindingType::AtomicCounter);

    auto is_sampler = [](const GLenum type)
    {
        switch (type)
        {
            case GL_SAMPLER_1D: case GL_SAMPLER_2D: case GL_SAMPLER_3D: case GL_SAMPLER_CUBE:
            case GL_SAMPLER_1D_SHADOW: case GL_SAMPLER_2D_SHADOW: case GL_SAMPLER_CUBE_SHADOW:
            case GL_SAMPLER_1D_ARRAY: case GL_SAMPLER_2D_ARRAY: case GL_SAMPLER_1D_ARRAY_SHADOW:
            case GL_SAMPLER_2D_ARRAY_SHADOW: case GL_SAMPLER_CUBE_MAP_ARRAY: case GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW:
            case GL_SAMPLER_2D_MULTISAMPLE: case GL_SAMPLER_2D_MULTISAMPLE_ARRAY:
            case GL_INT_SAMPLER_1D: case GL_INT_SAMPLER_2D: case GL_INT_SAMPLER_3D: case GL_INT_SAMPLER_CUBE:
            case GL_INT_SAMPLER_1D_ARRAY: case GL_INT_SAMPLER_2D_ARRAY: case GL_INT_SAMPLER_CUBE_MAP_ARRAY:
            case GL_INT_SAMPLER_2D_MULTISAMPLE: case GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY:
            case GL_UNSIGNED_INT_SAMPLER_1D: case GL_UNSIGNED_INT_SAMPLER_2D: case GL_UNSIGNED_INT_SAMPLER_3D:
            case GL_UNSIGNED_INT_SAMPLER_CUBE: case GL_UNSIGNED_INT_SAMPLER_1D_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
            case GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE:
            case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY: return true;
            default: return false;
        }
    };

    GLint count = 0;
    glGetProgramInterfaceiv(program, GL_UNIFORM, GL_ACTIVE_RESOURCES, &count);

    constexpr GLenum properties[] = { GL_TYPE, GL_LOCATION, GL_BLOCK_INDEX, GL_ARRAY_SIZE };

    for (GLint i = 0; i < count; ++i)
    {
        GLint values[4] = {};
        glGetProgramResourceiv(program, GL_UNIFORM, static_cast<GLuint>(i), 4, properties, 4, nullptr, values);
        if (!is_sampler(static_cast<GLenum>(values[0])) || values[1] < 0 || values[2] != -1)
        {
            continue;
        }

        for (GLint element = 0; element < values[3]; ++element)
        {
            GLint slot = 0;
            glGetUniformiv(program, values[1] + element, &slot);
            add(RHIBindingType::Texture, slot);
        }
    }
    return result;
}

std::uint64_t OpenGLBackend::create_buffer(const RHIBufferTarget target, const std::size_t size, const void* data, const RHIBufferUsage usage, const char* debug_name)
{
    GLuint handle = 0;
    glGenBuffers(1, &handle);

    // Buffer storage does not need to modify the currently bound vertex array.
    const GLenum gl_target = target == RHIBufferTarget::Index ? GL_COPY_WRITE_BUFFER : to_gl_target(target);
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
    m_cached_buffers.clear();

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
    const GLenum gl_target = target == RHIBufferTarget::Index ? GL_COPY_WRITE_BUFFER : to_gl_target(target);
    glBindBuffer(gl_target, to_gl_handle(handle));
    glBufferData(gl_target, static_cast<GLsizeiptr>(size), data, to_gl_usage(usage));
}

void OpenGLBackend::update_buffer(const std::uint64_t handle, const RHIBufferTarget target, const std::size_t offset, const std::size_t size, const void* data)
{
    const GLenum gl_target = target == RHIBufferTarget::Index ? GL_COPY_WRITE_BUFFER : to_gl_target(target);
    glBindBuffer(gl_target, to_gl_handle(handle));
    glBufferSubData(gl_target, static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(size), data);
}

void OpenGLBackend::bind_buffer_at(const std::uint64_t handle, const RHIBufferTarget target, const std::uint32_t binding)
{
    const auto key = (static_cast<std::uint64_t>(target) << 32) | binding;
    if (const auto it = m_cached_buffers.find(key); it != m_cached_buffers.end() && it->second == handle)
    {
        return;
    }

    glBindBufferBase(to_gl_target(target), binding, to_gl_handle(handle));
    m_cached_buffers[key] = handle;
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

void OpenGLBackend::transition_resource(const std::uint64_t handle, const RHIResourceKind kind, const RHIResourceState before, const RHIResourceState after)
{
    if (!handle || (before == after && before != RHIResourceState::StorageWrite)) return;

    GLbitfield bits = 0;
    if (kind == RHIResourceKind::Buffer)
    {
        if (before == RHIResourceState::StorageWrite)
        {
            bits |= GL_SHADER_STORAGE_BARRIER_BIT;
        }
        if (before == RHIResourceState::CopyDestination)
        {
            bits |= GL_BUFFER_UPDATE_BARRIER_BIT;
        }

        switch (after)
        {
            case RHIResourceState::StorageRead:
            case RHIResourceState::StorageWrite: bits |= GL_SHADER_STORAGE_BARRIER_BIT; break;
            case RHIResourceState::ShaderRead: bits |= GL_UNIFORM_BARRIER_BIT; break;
            case RHIResourceState::CopySource:
            case RHIResourceState::CopyDestination: bits |= GL_BUFFER_UPDATE_BARRIER_BIT; break;
            case RHIResourceState::IndirectArgument: bits |= GL_COMMAND_BARRIER_BIT; break;
            case RHIResourceState::VertexBuffer: bits |= GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT; break;
            case RHIResourceState::IndexBuffer: bits |= GL_ELEMENT_ARRAY_BARRIER_BIT; break;
            default: break;
        }
    }
    else
    {
        if (before == RHIResourceState::RenderTarget || before == RHIResourceState::DepthWrite)
        {
            bits |= GL_FRAMEBUFFER_BARRIER_BIT;
        }
        if (before == RHIResourceState::StorageWrite)
        {
            bits |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
        }
        if (before == RHIResourceState::CopyDestination)
        {
            bits |= GL_TEXTURE_UPDATE_BARRIER_BIT;
        }

        switch (after)
        {
            case RHIResourceState::ShaderRead:
                bits |= GL_TEXTURE_FETCH_BARRIER_BIT;
                break;
            case RHIResourceState::RenderTarget:
            case RHIResourceState::DepthWrite:
                bits |= GL_FRAMEBUFFER_BARRIER_BIT;
                break;
            case RHIResourceState::StorageRead:
            case RHIResourceState::StorageWrite:
                bits |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
                break;
            case RHIResourceState::CopySource:
            case RHIResourceState::CopyDestination:
                bits |= GL_TEXTURE_UPDATE_BARRIER_BIT;
                break;
            case RHIResourceState::Present:
                bits |= GL_FRAMEBUFFER_BARRIER_BIT;
                break;
            default: break;
        }
    }

    if (bits)
    {
        glMemoryBarrier(bits);
    }   
}

std::uint64_t OpenGLBackend::create_render_target(const RHIRenderTargetDescriptor& render_target_descriptor)
{
    if (render_target_descriptor.color_attachments.size() > static_cast<std::size_t>(m_capabilities.max_color_attachments))
    {
        throw std::invalid_argument("Render target exceeds the color attachment limit.");
    }

    for (const auto& attachment : render_target_descriptor.color_attachments)
    {
        if (!m_capabilities.supports_format(attachment.format))
        {
            throw std::invalid_argument("Unsupported render target format.");
        }
    }

    // Validations
    if (!render_target_descriptor.width || !render_target_descriptor.height || !render_target_descriptor.sample_count) // equal to zero
    {
        throw std::invalid_argument("Render target dimensions and sample count must be non-zero.");
    }
    if (render_target_descriptor.color_attachments.empty() && render_target_descriptor.depth_type == RHIDepthAttachmentType::None)
    {
        throw std::invalid_argument("A render target must have at least one color or depth attachment.");
    }
    if (render_target_descriptor.depth_type == RHIDepthAttachmentType::Texture2D && render_target_descriptor.sample_count > 1)
    {
        throw std::invalid_argument("Sampled depth textures are not supported for multisampled targets yet.");
    }
    if ((render_target_descriptor.depth_type == RHIDepthAttachmentType::Texture2DArray || render_target_descriptor.depth_type == RHIDepthAttachmentType::CubeArray)
        && (render_target_descriptor.sample_count > 1 || render_target_descriptor.depth_layer_count == 0))
    {
        throw std::invalid_argument("Layered depth targets require at least one layer and a sample count of one.");
    }
    if (render_target_descriptor.depth_type == RHIDepthAttachmentType::SharedTexture)
    {
        const auto shared = m_render_targets.find(render_target_descriptor.shared_depth_target);
        if (shared == m_render_targets.end())
        {
            throw std::invalid_argument("Shared depth source render target does not exist.");
        }
        if (shared->second.render_target_descriptor.depth_type != RHIDepthAttachmentType::Texture2D || shared->second.render_target_descriptor.sample_count != render_target_descriptor.sample_count
            || shared->second.render_target_descriptor.width != render_target_descriptor.width || shared->second.render_target_descriptor.height != render_target_descriptor.height || shared->second.depth_texture == 0)
        {
            throw std::invalid_argument("Shared depth targets must use a 2D depth texture and matching dimensions/sample count.");
        }
    }

    RenderTargetData target;
    target.render_target_descriptor = render_target_descriptor;

    glGenFramebuffers(1, &target.framebuffer);

    build_render_target(target);

    const std::uint64_t handle = m_next_render_target_handle++;
    m_render_targets.emplace(handle, std::move(target));
    return handle;
}

void OpenGLBackend::release_render_target_attachments(RenderTargetData& target, const bool preserve_owned_depth)
{
    m_cached_textures.clear();

    for (const std::uint32_t texture : target.color_attachments)
    {
        const GLuint id = texture;
        glDeleteTextures(1, &id);
    }

    target.color_attachments.clear();

    if (target.depth_texture && target.render_target_descriptor.depth_type != RHIDepthAttachmentType::SharedTexture && !preserve_owned_depth)
    {
        const GLuint id = target.depth_texture;
        glDeleteTextures(1, &id);
    }

    if (target.render_target_descriptor.depth_type == RHIDepthAttachmentType::SharedTexture || !preserve_owned_depth)
    {
        target.depth_texture = 0;
    }

    if (target.depth_renderbuffer)
    {
        const GLuint id = target.depth_renderbuffer;
        glDeleteRenderbuffers(1, &id);
        target.depth_renderbuffer = 0;
    }
}

void OpenGLBackend::build_render_target(RenderTargetData& target)
{
    m_cached_textures.clear();
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    release_render_target_attachments(target, true);

    std::vector<GLenum> draw_buffers;
    draw_buffers.reserve(target.render_target_descriptor.color_attachments.size());
    for (std::size_t index = 0; index < target.render_target_descriptor.color_attachments.size(); ++index)
    {
        const auto& attachment = target.render_target_descriptor.color_attachments[index];
        GLint internal_format = 0;
        GLenum pixel_format = GL_RGBA;
        to_gl_texture_format(attachment.format, internal_format, pixel_format);

        GLuint texture = 0;
        glGenTextures(1, &texture);
        if (target.render_target_descriptor.sample_count > 1)
        {
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, texture);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, static_cast<GLsizei>(target.render_target_descriptor.sample_count), internal_format,
                static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height), GL_TRUE);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(index), GL_TEXTURE_2D_MULTISAMPLE, texture, 0);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, internal_format, static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height),
                0, pixel_format, attachment.format == RHITextureFormat::R16F || attachment.format == RHITextureFormat::RGBA16F ? GL_FLOAT : GL_UNSIGNED_BYTE, nullptr);
            const GLenum filter = to_gl_filter(attachment.filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(index), GL_TEXTURE_2D, texture, 0);
        }
        target.color_attachments.push_back(texture);
        draw_buffers.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(index));
        if (!target.render_target_descriptor.debug_name.empty())
        {
            const std::string label = target.render_target_descriptor.debug_name + "_Color" + std::to_string(index);
            glObjectLabel(GL_TEXTURE, texture, -1, label.c_str());
        }
    }

    if (draw_buffers.empty())
    {
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
    }
    else
    {
        glDrawBuffers(static_cast<GLsizei>(draw_buffers.size()), draw_buffers.data());
    }

    switch (target.render_target_descriptor.depth_type)
    {
        case RHIDepthAttachmentType::None: break;
        case RHIDepthAttachmentType::Renderbuffer:
            glGenRenderbuffers(1, &target.depth_renderbuffer);
            glBindRenderbuffer(GL_RENDERBUFFER, target.depth_renderbuffer);

            if (target.render_target_descriptor.sample_count > 1)
            {
                glRenderbufferStorageMultisample(GL_RENDERBUFFER, static_cast<GLsizei>(target.render_target_descriptor.sample_count), GL_DEPTH24_STENCIL8,
                    static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height));
            }
            else
            {
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height));
            }

            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, target.depth_renderbuffer);

            break;
        case RHIDepthAttachmentType::Texture2D:
            if (target.render_target_descriptor.sample_count > 1)
            {
                throw std::invalid_argument("Sampled depth textures are not supported for multisampled targets yet.");
            }

            if (!target.depth_texture)
            {
                glGenTextures(1, &target.depth_texture);
            }
        
            glBindTexture(GL_TEXTURE_2D, target.depth_texture);

            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height), 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, target.depth_texture, 0);

            break;
        case RHIDepthAttachmentType::Texture2DArray:
        case RHIDepthAttachmentType::CubeArray:
        {
            if (target.render_target_descriptor.sample_count > 1 || target.render_target_descriptor.depth_layer_count == 0)
            {
                throw std::invalid_argument("Layered depth targets require at least one layer and a sample count of one.");
            }

            const bool cube = target.render_target_descriptor.depth_type == RHIDepthAttachmentType::CubeArray;
            const GLenum texture_target = cube ? GL_TEXTURE_CUBE_MAP_ARRAY : GL_TEXTURE_2D_ARRAY;
            const GLsizei layer_count = static_cast<GLsizei>(target.render_target_descriptor.depth_layer_count * (cube ? 6u : 1u));
            if (!target.depth_texture)
            {
                glGenTextures(1, &target.depth_texture);
            }

            glBindTexture(texture_target, target.depth_texture);

            glTexImage3D(texture_target, 0, GL_DEPTH_COMPONENT32F, static_cast<GLsizei>(target.render_target_descriptor.width), static_cast<GLsizei>(target.render_target_descriptor.height), layer_count, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
            glTexParameteri(texture_target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(texture_target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(texture_target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
            glTexParameteri(texture_target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
                
            if (cube)
            {
                glTexParameteri(texture_target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
            }

            glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, target.depth_texture, 0);

            break;
        }
        case RHIDepthAttachmentType::SharedTexture:
        {
            const auto shared = m_render_targets.find(target.render_target_descriptor.shared_depth_target);

            if (shared == m_render_targets.end() || shared->second.depth_texture == 0)
            {
                throw std::invalid_argument("Shared depth source has no owned depth texture.");
            }
            target.depth_texture = shared->second.depth_texture;

            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, target.depth_texture, 0);

            break;
        }
    }

    if (target.render_target_descriptor.depth_type == RHIDepthAttachmentType::Texture2DArray || target.render_target_descriptor.depth_type == RHIDepthAttachmentType::CubeArray)
    {
        glDrawBuffer(target.render_target_descriptor.color_attachments.empty() ? GL_NONE : GL_COLOR_ATTACHMENT0);
        glReadBuffer(target.render_target_descriptor.color_attachments.empty() ? GL_NONE : GL_COLOR_ATTACHMENT0);
    }
    if (!target.render_target_descriptor.debug_name.empty())
    {
        glObjectLabel(GL_FRAMEBUFFER, target.framebuffer, -1, target.render_target_descriptor.debug_name.c_str());
    }
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        B3D_LOG_ERROR("RHI render target '%s' is incomplete (status 0x%x).", target.render_target_descriptor.debug_name.c_str(), status);
    }

    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void OpenGLBackend::destroy_render_target(const std::uint64_t handle)
{
    const auto found = m_render_targets.find(handle);
    if (found == m_render_targets.end())
    {
        return;
    }

    release_render_target_attachments(found->second);

    if (found->second.framebuffer)
    {
        glDeleteFramebuffers(1, &found->second.framebuffer);
    }

    m_render_targets.erase(found);
}

void OpenGLBackend::resize_render_target(const std::uint64_t handle, const std::uint32_t width, const std::uint32_t height)
{
    const auto found = m_render_targets.find(handle);

    if (found == m_render_targets.end())
    {
        throw std::invalid_argument("Render target handle does not exist.");
    }
    if (!width || !height)
    {
        throw std::invalid_argument("Render target dimensions must be non-zero.");
    }

    found->second.render_target_descriptor.width = width;
    found->second.render_target_descriptor.height = height;

    build_render_target(found->second);
}

std::uint64_t OpenGLBackend::get_render_target_color_attachment(const std::uint64_t handle, const std::uint32_t index) const
{
    const auto found = m_render_targets.find(handle);

    if (found == m_render_targets.end() || index >= found->second.color_attachments.size())
    {
        return 0;
    }

    return found->second.color_attachments[index];
}

std::uint64_t OpenGLBackend::get_render_target_depth_attachment(const std::uint64_t handle) const
{
    const auto found = m_render_targets.find(handle);
    return found == m_render_targets.end() ? 0 : found->second.depth_texture;
}

void OpenGLBackend::resolve_render_target(const std::uint64_t source, const std::uint64_t destination, const std::uint32_t width, const std::uint32_t height)
{
    const auto source_target = m_render_targets.find(source);
    const auto destination_target = m_render_targets.find(destination);

    if (source_target == m_render_targets.end() || destination_target == m_render_targets.end())
    {
        throw std::invalid_argument("Resolve requires valid source and destination render targets.");
    }

    // Assign masks based on render target description
    GLbitfield mask = 0;
    if (!source_target->second.color_attachments.empty() && !destination_target->second.color_attachments.empty())
    {
        mask |= GL_COLOR_BUFFER_BIT;
    }
    if (source_target->second.render_target_descriptor.depth_type != RHIDepthAttachmentType::None && destination_target->second.render_target_descriptor.depth_type != RHIDepthAttachmentType::None)
    {
        mask |= GL_DEPTH_BUFFER_BIT;
    }
        
    if (!mask)
    {
        return;
    }

    glBindFramebuffer(GL_READ_FRAMEBUFFER, source_target->second.framebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, destination_target->second.framebuffer);
    glBlitFramebuffer(0, 0, static_cast<GLint>(width), static_cast<GLint>(height), 0, 0, static_cast<GLint>(width), static_cast<GLint>(height), mask, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
}

void OpenGLBackend::bind_render_target_layer(const std::uint64_t handle, const std::uint32_t layer)
{
    const auto found = m_render_targets.find(handle);

    if (found == m_render_targets.end())
    {
        throw std::invalid_argument("Render target handle does not exist.");
    }
    const auto type = found->second.render_target_descriptor.depth_type;
    if (type != RHIDepthAttachmentType::Texture2DArray && type != RHIDepthAttachmentType::CubeArray)
    {
        throw std::invalid_argument("Only layered depth targets support layer selection.");
    }

    const std::uint32_t layer_limit = found->second.render_target_descriptor.depth_layer_count * (type == RHIDepthAttachmentType::CubeArray ? 6u : 1u);
    if (layer >= layer_limit)
    {
        throw std::out_of_range("Render target depth layer is out of range.");
    }

    glBindFramebuffer(GL_FRAMEBUFFER, found->second.framebuffer);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, found->second.depth_texture, 0, static_cast<GLint>(layer));
    glViewport(0, 0, static_cast<GLsizei>(found->second.render_target_descriptor.width), static_cast<GLsizei>(found->second.render_target_descriptor.height));
}

std::uint64_t OpenGLBackend::create_swapchain(const RHISwapchainDescriptor& swapchain_descriptor)
{
    if (!m_surface.native_window)
    {
        throw std::logic_error("Initialize the OpenGL backend with a platform surface before creating a swapchain.");
    }
    if (!swapchain_descriptor.width || !swapchain_descriptor.height || !swapchain_descriptor.image_count)
    {
        throw std::invalid_argument("Swapchain dimensions and image count must be non-zero.");
    }
    if (swapchain_descriptor.present_mode == RHIPresentMode::Mailbox)
    {
        throw std::invalid_argument("OpenGL does not expose a mailbox presentation mode.");
    }
    if (!m_surface.gl_context.make_current(m_surface.native_window))
    {
        throw std::runtime_error("Unable to activate the OpenGL context.");
    }

    m_surface.gl_context.set_swap_interval(swapchain_descriptor.present_mode == RHIPresentMode::VSync ? 1 : 0);

    const std::uint64_t handle = m_next_swapchain_handle++;
    m_swapchains.emplace(handle, SwapchainData{ .descriptor = swapchain_descriptor, .image_acquired = false });

    return handle;
}

void OpenGLBackend::destroy_swapchain(const std::uint64_t handle)
{
    m_swapchains.erase(handle);
}

void OpenGLBackend::resize_swapchain(const std::uint64_t handle, const std::uint32_t width, const std::uint32_t height)
{
    const auto found_swapchain = m_swapchains.find(handle);

    if (found_swapchain == m_swapchains.end())
    {
        throw std::invalid_argument("Swapchain handle does not exist.");
    }
    if (found_swapchain->second.image_acquired)
    {
        throw std::logic_error("Present the acquired swapchain image before resizing.");
    }
    if (!width || !height)
    {
            return;
    }

    found_swapchain->second.descriptor.width = width;
    found_swapchain->second.descriptor.height = height;
}

void OpenGLBackend::set_swapchain_present_mode(const std::uint64_t handle, const RHIPresentMode mode)
{
    const auto it = m_swapchains.find(handle);
    if (it == m_swapchains.end() || it->second.image_acquired)
    {
        throw std::logic_error("Change presentation mode on a valid swapchain between frames.");
    }
    if (mode == RHIPresentMode::Mailbox)
    {
        throw std::invalid_argument("OpenGL does not expose a mailbox presentation mode.");
    }
    if (!m_surface.gl_context.make_current(m_surface.native_window))
    {
        throw std::runtime_error("Unable to activate the OpenGL context.");
    }

    m_surface.gl_context.set_swap_interval(mode == RHIPresentMode::VSync ? 1 : 0);
    it->second.descriptor.present_mode = mode;
}

std::uint32_t OpenGLBackend::acquire_next_image(const std::uint64_t handle)
{
    const auto found_swapchain = m_swapchains.find(handle);
    if (found_swapchain == m_swapchains.end())
    {
        throw std::invalid_argument("Swapchain handle does not exist.");
    }
    if (found_swapchain->second.image_acquired)
    {
        throw std::logic_error("A swapchain image is already acquired.");
    }

    // OpenGL exposes the default framebuffer directly, so there is no acquire step.
    found_swapchain->second.image_acquired = true;

    return 0;
}

void OpenGLBackend::present(const std::uint64_t handle)
{
    const auto found_swapchain = m_swapchains.find(handle);

    if (found_swapchain == m_swapchains.end())
    {
        throw std::invalid_argument("Swapchain handle does not exist.");
    }
    if (!found_swapchain->second.image_acquired)
    {
        throw std::logic_error("Acquire a swapchain image before presenting.");
    }
    if (!m_surface.native_window)
    {
        throw std::logic_error("The platform window for this swapchain is no longer available.");
    }

    if (!m_surface.gl_context.make_current(m_surface.native_window))
    {
        throw std::runtime_error("Unable to activate the OpenGL context for presentation.");
    }
    m_surface.gl_context.swap_buffers(m_surface.native_window);
    found_swapchain->second.image_acquired = false;
}

std::uint64_t OpenGLBackend::create_texture(const RHITextureDescriptor& desc)
{
    if (!m_capabilities.supports_format(desc.format))
    {
        throw std::invalid_argument("Unsupported texture format.");
    }

    m_cached_textures.clear();
    GLint internal_format = 0;
    GLenum pixel_format = GL_RGBA;

    to_gl_texture_format(desc.format, internal_format, pixel_format);

    const GLenum target = to_gl_texture_target(desc.dimension);
    const GLenum data_type = desc.data_type == RHIPixelDataType::Float32 ? GL_FLOAT : GL_UNSIGNED_BYTE;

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
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, internal_format, static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0, pixel_format, data_type, desc.cube_faces[face]);
        }
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }
    else if (desc.dimension == RHITextureDimension::Texture2DArray || desc.dimension == RHITextureDimension::CubeArray)
    {
        const GLsizei layers = static_cast<GLsizei>(desc.layer_count * (desc.dimension == RHITextureDimension::CubeArray ? 6u : 1u));
        glTexImage3D(target, 0, internal_format, static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), layers, 0, pixel_format, data_type, nullptr);
    }
    else if (desc.data)
    {
        glTexImage2D(target, 0, internal_format, static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0, pixel_format, data_type, desc.data);
    }
    else
    {
        glTexImage2D(target, 0, internal_format, static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0, pixel_format, data_type, nullptr);
    }
    if (desc.generate_mipmaps)
    {
        glGenerateMipmap(target);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

    if (desc.debug_name && *desc.debug_name)
    {
        glObjectLabel(GL_TEXTURE, texture, -1, desc.debug_name);
    }

    glBindTexture(target, 0);

    return texture;
}

void OpenGLBackend::destroy_texture(const std::uint64_t handle)
{
    m_cached_textures.clear();

    const GLuint texture = to_gl_handle(handle);
    if (texture)
    {
        glDeleteTextures(1, &texture);
    }
}

void OpenGLBackend::bind_texture(const std::uint64_t handle, const RHITextureDimension dimension, const std::uint32_t slot)
{
    if (slot >= static_cast<std::uint32_t>(m_capabilities.max_texture_units))
    {
        throw std::out_of_range("Texture slot exceeds device limits.");
    }

    if (const auto it = m_cached_textures.find(slot); it != m_cached_textures.end()
        && it->second.handle == handle && it->second.dimension == dimension)
    {
        return;
    }

    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(to_gl_texture_target(dimension), to_gl_handle(handle));
    m_cached_textures[slot] = { .handle = handle, .dimension = dimension };
}

void OpenGLBackend::unbind_texture(const RHITextureDimension dimension, const std::uint32_t slot)
{
    m_cached_textures.erase(slot);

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

    if (debug_name && *debug_name)
    {
        glObjectLabel(GL_SAMPLER, sampler, -1, debug_name);
    }

    return sampler;
}

void OpenGLBackend::destroy_sampler(const std::uint64_t handle)
{
    m_cached_samplers.clear();

    const GLuint sampler = to_gl_handle(handle);
    if (sampler)
    {
        glDeleteSamplers(1, &sampler);
    }
}

void OpenGLBackend::bind_sampler(const std::uint64_t handle, const std::uint32_t slot)
{
    if (const auto it = m_cached_samplers.find(slot); it != m_cached_samplers.end() && it->second == handle)
    {
        return;
    }

    glBindSampler(slot, to_gl_handle(handle));
    m_cached_samplers[slot] = handle;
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
        B3D_LOG_ERROR("Shader module '%s' (%s) failed to compile:\n%s", debug_name ? debug_name : "unnamed", shader_stage_name(stage), log.c_str());
        glDeleteShader(shader);
        return 0;
    }

    GLint log_length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
    if (log_length > 1)
    {
        std::string log(static_cast<std::size_t>(log_length), '\0');
        glGetShaderInfoLog(shader, log_length, nullptr, log.data());
        B3D_LOG_WARNING("Shader module '%s' (%s):\n%s", debug_name ? debug_name : "unnamed", shader_stage_name(stage), log.c_str());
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

std::uint64_t OpenGLBackend::create_pipeline(const RHIPipelineDescriptor& pipeline_descriptor)
{
    bool has_compute = false;
    bool has_vertex = false;
    bool has_fragment = false;

    for (std::size_t index = 0; index < pipeline_descriptor.shader_modules.size(); ++index)
    {
        const auto handle = pipeline_descriptor.shader_modules[index];
        if (handle)
        {
            GLint shader_type = 0;
            glGetShaderiv(to_gl_handle(handle), GL_SHADER_TYPE, &shader_type);
            if (static_cast<GLenum>(shader_type) != to_gl_shader_stage(static_cast<RHIShaderStage>(index))
                || (pipeline_descriptor.type == RHIPipelineType::Compute && index != static_cast<std::size_t>(RHIShaderStage::Compute)))
            {
                B3D_LOG_ERROR("Pipeline '%s' has an invalid shader stage at slot %u.", pipeline_descriptor.debug_name.empty() ? "unnamed" : pipeline_descriptor.debug_name.c_str(), static_cast<unsigned>(index));
                return 0;
            }
        }
        has_compute |= index == static_cast<std::size_t>(RHIShaderStage::Compute) && handle != 0;
        has_vertex |= index == static_cast<std::size_t>(RHIShaderStage::Vertex) && handle != 0;
        has_fragment |= index == static_cast<std::size_t>(RHIShaderStage::Fragment) && handle != 0;
    }
    if ((pipeline_descriptor.type == RHIPipelineType::Compute && !has_compute)
        || (pipeline_descriptor.type == RHIPipelineType::Graphics && (!has_vertex || !has_fragment || has_compute))
        || (pipeline_descriptor.type == RHIPipelineType::Compute && (has_vertex || has_fragment)))
    {
        B3D_LOG_ERROR("Pipeline '%s' is missing required shader stages.", pipeline_descriptor.debug_name.empty() ? "unnamed" : pipeline_descriptor.debug_name.c_str());
        return 0;
    }

    VertexArrayData vertex_array;
    if (pipeline_descriptor.type == RHIPipelineType::Graphics)
    {
        GLint max_color_attachments = 0;
        glGetIntegerv(GL_MAX_DRAW_BUFFERS, &max_color_attachments);

        if (pipeline_descriptor.color_blend_attachments.size() > static_cast<std::size_t>(max_color_attachments))
        {
            throw std::invalid_argument("Too many color blend attachments.");
        }

        GLint max_bindings = 0;
        GLint max_attributes = 0;
        GLint max_stride = 0;
        GLint max_offset = 0;
        glGetIntegerv(GL_MAX_VERTEX_ATTRIB_BINDINGS, &max_bindings);
        glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &max_attributes);
        max_stride = (std::numeric_limits<GLsizei>::max)();

        if (m_capabilities.api_major > 4 || (m_capabilities.api_major == 4 && m_capabilities.api_minor >= 4))
        {
            glGetIntegerv(GL_MAX_VERTEX_ATTRIB_STRIDE, &max_stride);
        }

        glGetIntegerv(GL_MAX_VERTEX_ATTRIB_RELATIVE_OFFSET, &max_offset);

        for (const auto& binding : pipeline_descriptor.vertex_input.bindings)
        {
            if (binding.binding >= static_cast<std::uint32_t>(max_bindings) || !binding.stride
                || binding.stride > static_cast<std::uint32_t>(max_stride)
                || !vertex_array.strides.emplace(binding.binding, binding.stride).second)
            {
                throw std::invalid_argument("Invalid or duplicate vertex binding.");
            }
        }

        std::vector<bool> locations(static_cast<std::size_t>(max_attributes), false);
        for (const auto& attribute : pipeline_descriptor.vertex_input.attributes)
        {
            const auto binding = vertex_array.strides.find(attribute.binding);
            const auto format = to_gl_vertex_format(attribute.format);

            if (attribute.location >= locations.size() || locations[attribute.location]
                || binding == vertex_array.strides.end() || attribute.offset > static_cast<std::uint32_t>(max_offset)
                || attribute.offset > binding->second || format.size > binding->second - attribute.offset)
            {
                throw std::invalid_argument("Invalid or duplicate vertex attribute.");
            }

            locations[attribute.location] = true;
        }
    }

    const GLuint program = glCreateProgram();
    for (const auto shader : pipeline_descriptor.shader_modules)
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
        B3D_LOG_ERROR("Pipeline '%s' failed to link:\n%s", pipeline_descriptor.debug_name.empty() ? "unnamed" : pipeline_descriptor.debug_name.c_str(), log.c_str());
        glDeleteProgram(program);
        return 0;
    }
    for (const auto shader : pipeline_descriptor.shader_modules)
    {
        if (shader)
        {
            glDetachShader(program, to_gl_handle(shader));
        }
    }

    if (!pipeline_descriptor.debug_name.empty())
    {
        glObjectLabel(GL_PROGRAM, program, -1, pipeline_descriptor.debug_name.c_str());
    }

    if (pipeline_descriptor.type == RHIPipelineType::Graphics)
    {
        glGenVertexArrays(1, &vertex_array.array);
        GLint previous_array = 0;
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previous_array);
        glBindVertexArray(vertex_array.array);
        for (const auto& attribute : pipeline_descriptor.vertex_input.attributes)
        {
            const auto format = to_gl_vertex_format(attribute.format);
            glEnableVertexAttribArray(attribute.location);
            if (format.integer)
            {
                glVertexAttribIFormat(attribute.location, format.components, format.type, attribute.offset);
            }
            else
            {
                glVertexAttribFormat(attribute.location, format.components, format.type, format.normalized ? GL_TRUE : GL_FALSE, attribute.offset);
            }
            glVertexAttribBinding(attribute.location, attribute.binding);
        }
        for (const auto& binding : pipeline_descriptor.vertex_input.bindings)
        {
            glVertexBindingDivisor(binding.binding, binding.instance_step_rate);
        }
        glBindVertexArray(static_cast<GLuint>(previous_array));
        m_vertex_arrays.emplace(program, std::move(vertex_array));
    }

    return program;
}

void OpenGLBackend::destroy_pipeline(const std::uint64_t handle)
{
    m_uniform_locations.erase(handle);

    if (m_cached_pipeline == handle)
    {
        m_cached_pipeline = 0;
    }

    if (const GLuint program = to_gl_handle(handle))
    {
        if (const auto it = m_vertex_arrays.find(handle); it != m_vertex_arrays.end())
        {
            const GLuint array = it->second.array;
            glDeleteVertexArrays(1, &array);
            m_vertex_arrays.erase(it);
        }
        if (m_bound_graphics_pipeline == handle)
        {
            m_bound_graphics_pipeline = 0;
        }
        glDeleteProgram(program);
    }
}

void OpenGLBackend::bind_pipeline(const std::uint64_t handle, const RHIPipelineDescriptor& pipeline_descriptor)
{
    if (m_cached_pipeline == handle && handle)
    {
        return;
    }

    glUseProgram(to_gl_handle(handle));

    m_cached_pipeline = handle;

    if (pipeline_descriptor.type == RHIPipelineType::Compute)
    {
        m_bound_graphics_pipeline = 0;
        return;
    }

    const auto array = m_vertex_arrays.find(handle);
    if (array == m_vertex_arrays.end())
    {
        throw std::invalid_argument("Graphics pipeline has no vertex array.");
    }

    glBindVertexArray(array->second.array);
    m_bound_graphics_pipeline = handle;
    if (pipeline_descriptor.depth_test)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }

    glDepthMask(pipeline_descriptor.depth_write ? GL_TRUE : GL_FALSE);
    glDepthFunc(to_gl_depth_compare(pipeline_descriptor.depth_compare));
    if (pipeline_descriptor.stencil_test)
    {
        glEnable(GL_STENCIL_TEST);
        apply_stencil_face(GL_FRONT, pipeline_descriptor.stencil_front);
        apply_stencil_face(GL_BACK, pipeline_descriptor.stencil_back);
    }
    else
    {
        glDisable(GL_STENCIL_TEST);
    }
    glFrontFace(pipeline_descriptor.front_face == RHIFrontFace::CounterClockwise ? GL_CCW : GL_CW);
    glPolygonMode(GL_FRONT_AND_BACK, pipeline_descriptor.fill_mode == RHIFillMode::Solid ? GL_FILL : GL_LINE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_POLYGON_OFFSET_LINE);
    glDisable(GL_POLYGON_OFFSET_POINT);
    if (pipeline_descriptor.depth_bias_enabled)
    {
        glEnable(pipeline_descriptor.fill_mode == RHIFillMode::Solid ? GL_POLYGON_OFFSET_FILL : GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(pipeline_descriptor.depth_bias_slope, pipeline_descriptor.depth_bias_constant);
    }

    if (pipeline_descriptor.cull_mode == RHICullMode::None)
    {
        glDisable(GL_CULL_FACE);
    }
    else
    {
        glEnable(GL_CULL_FACE);
        glCullFace(pipeline_descriptor.cull_mode == RHICullMode::Front ? GL_FRONT : GL_BACK);
    }

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (!pipeline_descriptor.color_blend_attachments.empty())
    {
        glDisable(GL_BLEND);
        for (GLuint index = 0; index < pipeline_descriptor.color_blend_attachments.size(); ++index)
        {
            const auto& blend = pipeline_descriptor.color_blend_attachments[index];
            if (blend.enabled) glEnablei(GL_BLEND, index);
            else glDisablei(GL_BLEND, index);
            glBlendFuncSeparatei(index, to_gl_blend_factor(blend.source_color), to_gl_blend_factor(blend.destination_color), to_gl_blend_factor(blend.source_alpha), to_gl_blend_factor(blend.destination_alpha));
            glBlendEquationSeparatei(index, to_gl_blend_operation(blend.color_operation), to_gl_blend_operation(blend.alpha_operation));
            glColorMaski(index, blend.write_mask[0], blend.write_mask[1], blend.write_mask[2], blend.write_mask[3]);
        }
        return;
    }
    glBlendEquation(GL_FUNC_ADD);
    switch (pipeline_descriptor.blend_mode)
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

void OpenGLBackend::bind_vertex_buffer(const std::uint32_t binding, const std::uint64_t handle, const std::size_t offset)
{
    const auto array = m_vertex_arrays.find(m_bound_graphics_pipeline);

    if (array == m_vertex_arrays.end() || !handle)
    {
        throw std::invalid_argument("Bind a graphics pipeline and a valid vertex buffer first.");
    }

    const auto stride = array->second.strides.find(binding);
    if (stride == array->second.strides.end())
    {
        throw std::invalid_argument("Vertex binding is not present in the pipeline layout.");
    }

    glBindVertexBuffer(binding, to_gl_handle(handle), static_cast<GLintptr>(offset), static_cast<GLsizei>(stride->second));
}

void OpenGLBackend::bind_index_buffer(const std::uint64_t handle)
{
    if (!m_bound_graphics_pipeline || !handle)
    {
        throw std::invalid_argument("Bind a graphics pipeline and a valid index buffer first.");
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, to_gl_handle(handle));
}

void OpenGLBackend::set_uniform(const std::uint64_t pipeline, const char* name, const RHIUniformType type, const void* data, const std::uint32_t count)
{
    const GLuint program = to_gl_handle(pipeline);
    auto& locations = m_uniform_locations[pipeline];
    auto [it, inserted] = locations.try_emplace(name, -1);
    if (inserted) it->second = glGetUniformLocation(program, name);
    const GLint location = it->second;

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
    if (render_pass_descriptor.swapchain != 0 && render_pass_descriptor.render_target != 0)
    {
        throw std::invalid_argument("A render pass cannot target both a swapchain and an offscreen render target.");
    }

    GLuint framebuffer = 0;
    std::uint32_t color_attachment_count = 1;
    bool has_depth = true;
    bool has_stencil = true;

    // Validation
    if (render_pass_descriptor.swapchain != 0)
    {
        const auto swapchain = m_swapchains.find(render_pass_descriptor.swapchain);
        if (swapchain == m_swapchains.end())
        {
            throw std::invalid_argument("Render pass references an unknown swapchain.");
        }
        if (!swapchain->second.image_acquired)
        {
            throw std::logic_error("Acquire a swapchain image before rendering to it.");
        }
    }
    if (render_pass_descriptor.render_target != 0)
    {
        const auto target = m_render_targets.find(render_pass_descriptor.render_target);
        if (target == m_render_targets.end())
        {
            throw std::invalid_argument("Render pass references an unknown render target.");
        }

        framebuffer = target->second.framebuffer;
        color_attachment_count = static_cast<std::uint32_t>(target->second.color_attachments.size());

        const auto depth_type = target->second.render_target_descriptor.depth_type;
        has_depth = depth_type != RHIDepthAttachmentType::None;
        has_stencil = depth_type == RHIDepthAttachmentType::Renderbuffer || depth_type == RHIDepthAttachmentType::Texture2D || depth_type == RHIDepthAttachmentType::SharedTexture;
    }

    if (!render_pass_descriptor.color_operations.empty() && render_pass_descriptor.color_operations.size() != color_attachment_count)
    {
        throw std::invalid_argument("Color operations must match the render target's attachment count.");
    }

    if (render_pass_descriptor.use_depth_stencil_operations && framebuffer != 0)
    {
        const auto& ops = render_pass_descriptor.depth_stencil_operations;
        if ((!has_depth && (ops.depth_load != RHILoadOperation::Load || ops.depth_store != RHIStoreOperation::Store))
            || (!has_stencil && (ops.stencil_load != RHILoadOperation::Load || ops.stencil_store != RHIStoreOperation::Store)))
        {
            throw std::invalid_argument("Render pass operations reference a missing depth or stencil attachment.");
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    m_previous_framebuffer_srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB) == GL_TRUE;
    if (render_pass_descriptor.srgb_write)
    {
        glEnable(GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(GL_FRAMEBUFFER_SRGB);
    }

    if (render_pass_descriptor.width && render_pass_descriptor.height)
    {
        glViewport(0, 0, static_cast<GLsizei>(render_pass_descriptor.width), static_cast<GLsizei>(render_pass_descriptor.height));
    }

    glDisable(GL_SCISSOR_TEST);

    m_discard_attachments.clear();
    std::vector<GLenum> discard_on_load;
    for (std::uint32_t index = 0; index < color_attachment_count; ++index)
    {
        const bool explicit_ops = !render_pass_descriptor.color_operations.empty();
        const auto load = explicit_ops ? render_pass_descriptor.color_operations[index].load
                    : (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Color) ? RHILoadOperation::Clear : RHILoadOperation::Load);
        const GLenum attachment = framebuffer ? GL_COLOR_ATTACHMENT0 + index : GL_COLOR;
        if (load == RHILoadOperation::DontCare)
        {
            discard_on_load.push_back(attachment);
        }
        if (explicit_ops && render_pass_descriptor.color_operations[index].store == RHIStoreOperation::DontCare)
        {
            m_discard_attachments.push_back(attachment);
        }
    }

    const auto depth_operations = render_pass_descriptor.depth_stencil_operations;
    const auto depth_load = render_pass_descriptor.use_depth_stencil_operations ? depth_operations.depth_load
                            : (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Depth) ? RHILoadOperation::Clear : RHILoadOperation::Load);
    const auto stencil_load = render_pass_descriptor.use_depth_stencil_operations ? depth_operations.stencil_load
                            : (has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Stencil) ? RHILoadOperation::Clear : RHILoadOperation::Load);

    if (has_depth && depth_load == RHILoadOperation::DontCare)
    {
        discard_on_load.push_back(framebuffer ? GL_DEPTH_ATTACHMENT : GL_DEPTH);
    }
    if (has_stencil && stencil_load == RHILoadOperation::DontCare)
    {
        discard_on_load.push_back(framebuffer ? GL_STENCIL_ATTACHMENT : GL_STENCIL);
    }
    if (render_pass_descriptor.use_depth_stencil_operations)
    {
        if (has_depth && depth_operations.depth_store == RHIStoreOperation::DontCare)
        {
            m_discard_attachments.push_back(framebuffer ? GL_DEPTH_ATTACHMENT : GL_DEPTH);
        }
        if (has_stencil && depth_operations.stencil_store == RHIStoreOperation::DontCare)
        {
            m_discard_attachments.push_back(framebuffer ? GL_STENCIL_ATTACHMENT : GL_STENCIL);
        }
    }
    if (!discard_on_load.empty())
    {
        glInvalidateFramebuffer(GL_FRAMEBUFFER, static_cast<GLsizei>(discard_on_load.size()), discard_on_load.data());
    }
    for (std::uint32_t index = 0; index < color_attachment_count; ++index)
    {
        const bool explicit_ops = !render_pass_descriptor.color_operations.empty();
        const bool clear = explicit_ops ? render_pass_descriptor.color_operations[index].load == RHILoadOperation::Clear
                            : has_clear_flag(render_pass_descriptor.clear_flags, RHIClearFlags::Color);

        if (clear)
        {
            const auto& clear_value = explicit_ops ? render_pass_descriptor.color_operations[index].clear_color
                                                        : (index < render_pass_descriptor.color_clear_values.size() ? render_pass_descriptor.color_clear_values[index] : render_pass_descriptor.clear_color);
            GLboolean mask[4];
            glGetBooleani_v(GL_COLOR_WRITEMASK, index, mask);
            glColorMaski(index, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glClearBufferfv(GL_COLOR, static_cast<GLint>(index), clear_value.data());
            glColorMaski(index, mask[0], mask[1], mask[2], mask[3]);
        }
    }
    if (has_depth && depth_load == RHILoadOperation::Clear)
    {
        GLboolean mask;
        glGetBooleanv(GL_DEPTH_WRITEMASK, &mask);
        glDepthMask(GL_TRUE);
        glClearBufferfv(GL_DEPTH, 0, &render_pass_descriptor.clear_depth);
        glDepthMask(mask);
    }
    if (has_stencil && stencil_load == RHILoadOperation::Clear)
    {
        GLint front_mask, back_mask;
        glGetIntegerv(GL_STENCIL_WRITEMASK, &front_mask);
        glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &back_mask);
        glStencilMask(~0u);
        const GLint stencil = static_cast<GLint>(render_pass_descriptor.clear_stencil);
        glClearBufferiv(GL_STENCIL, 0, &stencil);
        glStencilMaskSeparate(GL_FRONT, static_cast<GLuint>(front_mask));
        glStencilMaskSeparate(GL_BACK, static_cast<GLuint>(back_mask));
    }
}

void OpenGLBackend::end_render_pass()
{
    if (!m_discard_attachments.empty())
    {
        glInvalidateFramebuffer(GL_FRAMEBUFFER, static_cast<GLsizei>(m_discard_attachments.size()), m_discard_attachments.data());
        m_discard_attachments.clear();
    }

    if (m_previous_framebuffer_srgb)
    {
        glEnable(GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(GL_FRAMEBUFFER_SRGB);
    }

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
    if (dimension == RHITextureDimension::Texture2DArray || dimension == RHITextureDimension::CubeArray)
    {
        throw std::invalid_argument("Texture-array copies require an explicit layer range, which this command does not expose yet.");
    }

    const GLenum target = to_gl_texture_target(dimension);
    const GLsizei depth = dimension == RHITextureDimension::Cube ? 6 : 1;
    glCopyImageSubData(to_gl_handle(source), target, 0, 0, 0, 0, to_gl_handle(destination), target, 0, 0, 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), depth);
}
