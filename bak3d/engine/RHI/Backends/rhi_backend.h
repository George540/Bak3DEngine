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

#include <cstdint>
#include <array>
#include <stdexcept>
#include <string>
#include <vector>

enum class RHIBufferTarget : std::uint8_t
{
    Vertex,
    Index,
    Uniform,
    Storage,
    AtomicCounter,
    DrawIndirect,
    DispatchIndirect
};

enum class RHIBufferUsage : std::uint8_t
{
    Static,
    Dynamic,
    Stream
};

enum class RHIBarrier : std::uint8_t
{
    StorageBuffer
};

enum class RHIResourceKind : std::uint8_t
{
    Buffer,
    Texture
};

enum class RHIResourceState : std::uint8_t
{
    Undefined,
    RenderTarget,
    DepthWrite,
    ShaderRead,
    StorageRead,
    StorageWrite,
    CopySource,
    CopyDestination,
    IndirectArgument,
    VertexBuffer,
    IndexBuffer,
    Present
};

enum class RHITextureDimension : std::uint8_t
{
    Texture2D,
    Texture2DMultisample,
    Cube,
    Texture2DArray,
    CubeArray
};

enum class RHITextureFormat : std::uint8_t
{
    R8,
    RGB8,
    RGBA8,
    R16F,
    RGBA16F
};

enum class RHIDepthAttachmentType : std::uint8_t
{
    None,
    Renderbuffer,
    Texture2D,
    Texture2DArray,
    CubeArray,
    SharedTexture
};

enum class RHIAddressMode : std::uint8_t
{
    Repeat,
    ClampToEdge,
    ClampToBorder
};

enum class RHIFilter : std::uint8_t
{
    Nearest,
    Linear
};

enum class RHIMipmapMode : std::uint8_t
{
    None,
    Nearest,
    Linear
};

struct RHIColorAttachmentDescriptor
{
    RHITextureFormat format = RHITextureFormat::RGBA8;
    RHIFilter filter = RHIFilter::Linear;
};

struct RHIRenderTargetDescriptor
{
    std::string debug_name;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::vector<RHIColorAttachmentDescriptor> color_attachments { { .format = RHITextureFormat::RGBA16F, .filter = RHIFilter::Linear } };
    RHIDepthAttachmentType depth_type = RHIDepthAttachmentType::Renderbuffer;
    std::uint64_t shared_depth_target = 0; // SharedTexture borrows a 2D depth texture from this target and keeps the owner alive longer
    std::uint32_t depth_layer_count = 1;
    std::uint32_t sample_count = 1;
};

struct RHITextureDescriptor
{
    const char* debug_name = nullptr;
    RHITextureDimension dimension = RHITextureDimension::Texture2D;
    RHITextureFormat format = RHITextureFormat::RGBA8;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t layer_count = 1;
    const std::uint8_t* data = nullptr;
    std::size_t data_size = 0;
    const std::uint8_t* cube_faces[6] = {};
    std::size_t cube_face_size = 0;
    bool generate_mipmaps = false;
};

struct RHISamplerDescriptor
{
    RHIAddressMode address_u = RHIAddressMode::Repeat;
    RHIAddressMode address_v = RHIAddressMode::Repeat;
    RHIAddressMode address_w = RHIAddressMode::Repeat;
    RHIFilter min_filter = RHIFilter::Linear;
    RHIFilter mag_filter = RHIFilter::Linear;
    RHIMipmapMode mipmap_mode = RHIMipmapMode::None;
};

enum class RHIShaderStage : std::uint8_t
{
    Vertex,
    Geometry,
    Fragment,
    Compute,
    TessControl,
    TessEval,
    Count
};

enum class RHIPipelineType : std::uint8_t
{
    Graphics,
    Compute
};

enum class RHITopology : std::uint8_t
{
    Triangles,
    Lines,
    Points,
    TriangleStrip,
    LineStrip
};

enum class RHICullMode : std::uint8_t
{
    None,
    Front,
    Back
};

enum class RHIBlendMode : std::uint8_t
{
    Disabled,
    Alpha,
    Additive
};

enum class RHIDepthCompare : std::uint8_t
{
    Never,
    Less,
    Equal,
    LessEqual,
    Greater,
    NotEqual,
    GreaterEqual,
    Always
};

enum class RHIUniformType : std::uint8_t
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
    Mat4
};

enum class RHIIndexType : std::uint8_t
{
    UInt16,
    UInt32
};

enum class RHIClearFlags : std::uint8_t
{
    None = 0,
    Color = 1,
    Depth = 2,
    Stencil = 4
};

inline RHIClearFlags operator|(const RHIClearFlags lhs, const RHIClearFlags rhs)
{
    return static_cast<RHIClearFlags>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

inline bool has_clear_flag(const RHIClearFlags flags, const RHIClearFlags flag)
{
    return (static_cast<std::uint8_t>(flags) & static_cast<std::uint8_t>(flag)) != 0;
}

struct RHIViewport
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float min_depth = 0.0f;
    float max_depth = 1.0f;
};

struct RHIScissor
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

struct RHIRenderPassDescriptor
{
    std::string debug_name;
    std::uint64_t render_target = 0; // 0 represents the swapchain/back buffer.
    std::uint64_t swapchain = 0; // Optional explicit surface selection when rendering to the back buffer.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    RHIClearFlags clear_flags = RHIClearFlags::None;
    std::uint32_t color_attachment_count = 1;
    std::array<float, 4> clear_color { 0.0f, 0.0f, 0.0f, 1.0f };
    std::vector<std::array<float, 4>> color_clear_values;
    float clear_depth = 1.0f;
    std::uint32_t clear_stencil = 0;
};

// GPU argument-buffer layouts use fixed-width fields so they can be generated
// by either CPU code or compute shaders on every backend.
struct RHIDrawArraysIndirectCommand
{
    std::uint32_t vertex_count = 0;
    std::uint32_t instance_count = 1;
    std::uint32_t first_vertex = 0;
    std::uint32_t first_instance = 0;
};
static_assert(sizeof(RHIDrawArraysIndirectCommand) == 16);

struct RHIDrawIndexedIndirectCommand
{
    std::uint32_t index_count = 0;
    std::uint32_t instance_count = 1;
    std::uint32_t first_index = 0;
    std::int32_t base_vertex = 0;
    std::uint32_t first_instance = 0;
};
static_assert(sizeof(RHIDrawIndexedIndirectCommand) == 20);

struct RHIDispatchIndirectCommand
{
    std::uint32_t groups_x = 1;
    std::uint32_t groups_y = 1;
    std::uint32_t groups_z = 1;
};
static_assert(sizeof(RHIDispatchIndirectCommand) == 12);

struct RHIPipelineDescriptor
{
    std::string debug_name;
    RHIPipelineType type = RHIPipelineType::Graphics;
    std::array<std::uint64_t, static_cast<std::size_t>(RHIShaderStage::Count)> shader_modules {};
    RHITopology topology = RHITopology::Triangles;
    RHICullMode cull_mode = RHICullMode::Back;
    RHIBlendMode blend_mode = RHIBlendMode::Disabled;
    bool depth_test = true;
    bool depth_write = true;
    RHIDepthCompare depth_compare = RHIDepthCompare::Less;
};

enum class RHIBackendType
{
    OpenGL,
    D3D12,
    D3D11,
    Vulkan,
    Metal4
};

enum class RHISurfacePlatform : std::uint8_t
{
    GLFW,
    Win32,
    X11,
    Wayland,
    Cocoa,
    MetalLayer
};

/** Native window/surface data supplied by the platform layer. The RHI does not create windows or process input. */
struct RHISurfaceDescriptor
{
    RHISurfacePlatform platform = RHISurfacePlatform::GLFW;
    void* native_window = nullptr;
    void* native_display = nullptr;
    void* native_layer = nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

enum class RHIPresentMode : std::uint8_t
{
    VSync,
    Immediate,
    Mailbox
};

struct RHISwapchainDescriptor
{
    std::string debug_name;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t image_count = 3; // Desired back-buffer count (if not chosen internally by API). Triple-buffered by default.
    RHITextureFormat color_format = RHITextureFormat::RGBA8;
    RHIPresentMode present_mode = RHIPresentMode::VSync;
};

struct RHICapabilities
{
    std::string device_name;
    int api_major = 0;
    int api_minor = 0;
    int max_compute_work_group_count[3] = {};
    int max_compute_work_group_size[3] = {};
    int max_compute_work_group_invocations = 0;
    int max_geometry_output_vertices = 0;
    int max_geometry_output_components = 0;
    int max_geometry_shader_invocations = 0;
};

/**
 * The Render Hardware Interface module. An abstraction layer that handles all Graphics API at once.
 * GPU operations are expressed in backend-neutral terms.
 * Return values must be a common RHI handle (like an ID) and not an API object.
 */
class RHIBackend
{
public:
    virtual ~RHIBackend() = default;
    RHIBackend(const RHIBackend&) = delete;
    RHIBackend& operator=(const RHIBackend&) = delete;

    virtual bool initialize(const RHISurfaceDescriptor& surface) = 0;
    virtual void shutdown() = 0;

    virtual RHIBackendType get_type() const = 0;
    virtual const RHICapabilities& get_capabilities() const = 0;

    // GPU resource operations
    virtual std::uint64_t create_buffer(RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage, const char* debug_name) = 0;
    virtual void destroy_buffer(std::uint64_t handle) = 0;
    virtual void bind_buffer(std::uint64_t handle, RHIBufferTarget target) = 0;
    virtual void unbind_buffer(RHIBufferTarget target) = 0;
    virtual void replace_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t size, const void* data, RHIBufferUsage usage) = 0;
    virtual void update_buffer(std::uint64_t handle, RHIBufferTarget target, std::size_t offset, std::size_t size, const void* data) = 0;
    virtual void bind_buffer_at(std::uint64_t handle, RHIBufferTarget target, std::uint32_t binding) = 0;
    virtual void clear_storage_buffer(std::uint64_t handle) = 0;
    virtual bool write_atomic_counter(std::uint64_t handle, std::uint32_t value) = 0;
    virtual bool read_atomic_counter(std::uint64_t handle, std::uint32_t& value) = 0;
    virtual void insert_barrier(RHIBarrier barrier) = 0;
    virtual void transition_resource(std::uint64_t handle, RHIResourceKind kind, RHIResourceState before, RHIResourceState after) = 0;

    // Render Targets
    virtual std::uint64_t create_render_target(const RHIRenderTargetDescriptor& desc) = 0;
    virtual void destroy_render_target(std::uint64_t handle) = 0;
    virtual void resize_render_target(std::uint64_t handle, std::uint32_t width, std::uint32_t height) = 0;
    virtual std::uint64_t get_render_target_color_attachment(std::uint64_t handle, std::uint32_t index) const = 0;
    virtual std::uint64_t get_render_target_depth_attachment(std::uint64_t handle) const = 0;
    virtual void resolve_render_target(std::uint64_t source, std::uint64_t destination, std::uint32_t width, std::uint32_t height) = 0;
    virtual void bind_render_target_layer(std::uint64_t handle, std::uint32_t layer) = 0;

    // Presentation (GL maps this to the window's default framebuffer and buffer swap).
    virtual std::uint64_t create_swapchain(const RHISwapchainDescriptor& desc) = 0;
    virtual void destroy_swapchain(std::uint64_t handle) = 0;
    virtual void resize_swapchain(std::uint64_t handle, std::uint32_t width, std::uint32_t height) = 0;
    virtual std::uint32_t acquire_next_image(std::uint64_t handle) = 0;
    virtual void present(std::uint64_t handle) = 0;

    // Texture operations
    virtual std::uint64_t create_texture(const RHITextureDescriptor& desc) = 0;
    virtual void destroy_texture(std::uint64_t handle) = 0;
    virtual void bind_texture(std::uint64_t handle, RHITextureDimension dimension, std::uint32_t slot) = 0;
    virtual void unbind_texture(RHITextureDimension dimension, std::uint32_t slot) = 0;
    virtual std::uint64_t create_sampler(const RHISamplerDescriptor& desc, const char* debug_name) = 0;
    virtual void destroy_sampler(std::uint64_t handle) = 0;
    virtual void bind_sampler(std::uint64_t handle, std::uint32_t slot) = 0;

    // Shader Modules and Pipeline State
    virtual std::uint64_t create_shader_module(RHIShaderStage stage, const char* source, const char* debug_name) = 0;
    virtual void destroy_shader_module(std::uint64_t handle) = 0;
    virtual std::uint64_t create_pipeline(const RHIPipelineDescriptor& desc) = 0;
    virtual void destroy_pipeline(std::uint64_t handle) = 0;
    virtual void bind_pipeline(std::uint64_t handle, const RHIPipelineDescriptor& desc) = 0;
    virtual void set_uniform(std::uint64_t pipeline, const char* name, RHIUniformType type, const void* data, std::uint32_t count) = 0;

    // Command operations;
    // - Immediate backends execute here (ex: OpenGL)
    // - Deferred backends record them (ex: Vulkan, D3D12)
    virtual void begin_render_pass(const RHIRenderPassDescriptor& desc) = 0;
    virtual void end_render_pass() = 0;
    virtual void set_viewport(const RHIViewport& viewport) = 0;
    virtual void set_scissor(const RHIScissor& scissor) = 0;
    virtual void draw(RHITopology topology, std::uint32_t vertex_count, std::uint32_t first_vertex, std::uint32_t instance_count) = 0;
    virtual void draw_indexed(RHITopology topology, RHIIndexType index_type, std::uint32_t index_count, std::uint32_t first_index, std::int32_t base_vertex, std::uint32_t instance_count) = 0;
    virtual void draw_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint64_t byte_offset) = 0;
    virtual void draw_multi_indirect(RHITopology topology, std::uint64_t argument_buffer, bool indexed, RHIIndexType index_type, std::uint32_t draw_count, std::uint32_t stride) = 0;
    virtual void dispatch(std::uint32_t groups_x, std::uint32_t groups_y, std::uint32_t groups_z) = 0;
    virtual void dispatch_indirect(std::uint64_t argument_buffer, std::uint64_t byte_offset) = 0;
    virtual void copy_buffer(std::uint64_t source, std::uint64_t destination, std::uint64_t source_offset, std::uint64_t destination_offset, std::uint64_t size) = 0;
    virtual void copy_texture(std::uint64_t source, std::uint64_t destination, RHITextureDimension dimension, std::uint32_t width, std::uint32_t height) = 0;

    static void set_active(RHIBackend* backend) { s_active_backend = backend; };
    static RHIBackend& active() { if (!s_active_backend) { throw std::runtime_error("No active RHI backend."); } return *s_active_backend;};

protected:
    RHIBackend() = default;

private:
    inline static RHIBackend* s_active_backend = nullptr;
};
