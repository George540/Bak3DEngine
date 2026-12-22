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

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace RHI
{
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

    enum class RHIRetiredResourceType : std::uint8_t
    {
        Buffer,
        Texture,
        Sampler,
        ShaderModule,
        Pipeline,
        RenderTarget
    };

    enum class RHIFenceStatus : std::uint8_t
    {
        Signaled,
        Timeout,
        Failed
    };

    enum class RHIResourceState : std::uint8_t
    {
        Undefined, // No valid previous contents are assumed
        RenderTarget, // Used for rendering color output
        DepthWrite, // Used for depth output
        ShaderRead, // Read by a shader
        StorageRead, // Read through storage access
        StorageWrite, // Written through storage access
        CopySource, // Source of a copy
        CopyDestination, // Destination of a copy
        IndirectArgument, // GPU draw of dispatch arguments
        VertexBuffer, // Vertex input
        IndexBuffer, // Index input
        Present // Present final state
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
        RGBA16F,
        RG16F,
        R32F,
        RG32F,
        RGBA32F,
        SRGB8,
        SRGBA8,
        Count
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

    enum class RHIPixelDataType : std::uint8_t
    {
        UInt8,
        Float32
    };

    inline std::size_t texture_component_count(const RHITextureFormat format)
    {
        switch (format)
        {
            case RHITextureFormat::R8: case RHITextureFormat::R16F: case RHITextureFormat::R32F:
                return 1;
            case RHITextureFormat::RG16F: case RHITextureFormat::RG32F:
                return 2;
            case RHITextureFormat::RGB8: case RHITextureFormat::SRGB8:
                return 3;
            case RHITextureFormat::RGBA8: case RHITextureFormat::SRGBA8:
            case RHITextureFormat::RGBA16F: case RHITextureFormat::RGBA32F:
                return 4;
            case RHITextureFormat::Count:
                return 0;
        }
        return 0;
    }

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
        RHIPixelDataType data_type = RHIPixelDataType::UInt8;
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

    enum class RHIVertexFormat : std::uint8_t
    {
        Float,
        Float2,
        Float3,
        Float4,
        Int,
        Int2,
        Int3,
        Int4,
        UInt,
        UInt2,
        UInt3,
        UInt4,
        UNorm8x4
    };

    struct RHIVertexBinding
    {
        std::uint32_t binding = 0;
        std::uint32_t stride = 0;
        std::uint32_t instance_step_rate = 0; // 0 advances per vertex, 1 per instance
        bool operator==(const RHIVertexBinding&) const = default;
    };

    struct RHIVertexAttribute
    {
        std::uint32_t location = 0;
        std::uint32_t binding = 0;
        RHIVertexFormat format = RHIVertexFormat::Float3;
        std::uint32_t offset = 0;
        bool operator==(const RHIVertexAttribute&) const = default;
    };

    struct RHIVertexInputLayout
    {
        std::vector<RHIVertexBinding> bindings;
        std::vector<RHIVertexAttribute> attributes;
        bool operator==(const RHIVertexInputLayout&) const = default;
    };

    enum class RHIBlendFactor : std::uint8_t
    {
        Zero,
        One,
        SourceColor,
        OneMinusSourceColor,
        DestinationColor,
        OneMinusDestinationColor,
        SourceAlpha,
        OneMinusSourceAlpha,
        DestinationAlpha,
        OneMinusDestinationAlpha
    };

    enum class RHIBlendOperation : std::uint8_t
    {
        Add,
        Subtract,
        ReverseSubtract,
        Min,
        Max
    };

    struct RHIColorBlendAttachment
    {
        bool enabled = false;
        RHIBlendFactor source_color = RHIBlendFactor::One;
        RHIBlendFactor destination_color = RHIBlendFactor::Zero;
        RHIBlendFactor source_alpha = RHIBlendFactor::One;
        RHIBlendFactor destination_alpha = RHIBlendFactor::Zero;
        RHIBlendOperation color_operation = RHIBlendOperation::Add;
        RHIBlendOperation alpha_operation = RHIBlendOperation::Add;
        std::array<bool, 4> write_mask { true, true, true, true };
        bool operator==(const RHIColorBlendAttachment&) const = default;
    };

    enum class RHILoadOperation : std::uint8_t
    {
        Load,
        Clear,
        DontCare
    };

    enum class RHIStoreOperation : std::uint8_t
    {
        Store,
        DontCare
    };

    struct RHIColorAttachmentOperations
    {
        RHILoadOperation load = RHILoadOperation::Load;
        RHIStoreOperation store = RHIStoreOperation::Store;
        std::array<float, 4> clear_color { 0.0f, 0.0f, 0.0f, 1.0f };
    };

    struct RHIDepthStencilOperations
    {
        RHILoadOperation depth_load = RHILoadOperation::Load;
        RHIStoreOperation depth_store = RHIStoreOperation::Store;
        RHILoadOperation stencil_load = RHILoadOperation::Load;
        RHIStoreOperation stencil_store = RHIStoreOperation::Store;
    };

    enum class RHIBindingType : std::uint8_t
    {
        UniformBuffer,
        StorageBuffer,
        AtomicCounter,
        Texture
    };

    struct RHIBindingRequirement
    {
        RHIBindingType type = RHIBindingType::UniformBuffer;
        std::uint32_t slot = 0;
        bool required = true;
        bool operator==(const RHIBindingRequirement&) const = default;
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

    enum class RHIFrontFace : std::uint8_t
    {
        CounterClockwise,
        Clockwise
    };

    enum class RHIFillMode : std::uint8_t
    {
        Solid,
        Wireframe
    };

    enum class RHIStencilOperation : std::uint8_t
    {
        Keep,
        Zero,
        Replace,
        IncrementClamp,
        DecrementClamp,
        Invert,
        IncrementWrap,
        DecrementWrap
    };

    struct RHIStencilFace
    {
        RHIDepthCompare compare = RHIDepthCompare::Always;
        RHIStencilOperation fail = RHIStencilOperation::Keep;
        RHIStencilOperation depth_fail = RHIStencilOperation::Keep;
        RHIStencilOperation pass = RHIStencilOperation::Keep;
        std::uint32_t reference = 0;
        std::uint32_t read_mask = 0xff;
        std::uint32_t write_mask = 0xff;
        bool operator==(const RHIStencilFace&) const = default;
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
        std::uint64_t render_target = 0; // 0 represents the swapchain/back buffer
        std::uint64_t swapchain = 0; // Optional explicit surface selection when rendering to the back buffer
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        RHIClearFlags clear_flags = RHIClearFlags::None;
        std::uint32_t color_attachment_count = 1;
        std::array<float, 4> clear_color { 0.0f, 0.0f, 0.0f, 1.0f };
        std::vector<std::array<float, 4>> color_clear_values;
        float clear_depth = 1.0f;
        std::uint32_t clear_stencil = 0;
        std::vector<RHIColorAttachmentOperations> color_operations; // replace legacy clear flags when supplied
        bool use_depth_stencil_operations = false;
        RHIDepthStencilOperations depth_stencil_operations;
        bool srgb_write = true; // false for already-encoded content (UI)
    };

    // GPU argument-buffer layouts use fixed-width fields so they can be generated by either CPU code or compute shaders on every backend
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
        RHIVertexInputLayout vertex_input;
        std::vector<RHIColorBlendAttachment> color_blend_attachments; // Empty uses blend_mode for all attachments.
        std::vector<RHIBindingRequirement> binding_layout;
        RHIFrontFace front_face = RHIFrontFace::CounterClockwise;
        RHIFillMode fill_mode = RHIFillMode::Solid;
        bool depth_bias_enabled = false;
        float depth_bias_constant = 0.0f;
        float depth_bias_slope = 0.0f;
        bool stencil_test = false;
        RHIStencilFace stencil_front;
        RHIStencilFace stencil_back;
        bool reflect_bindings = false;
        bool operator==(const RHIPipelineDescriptor&) const = default;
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

    // Optional OpenGL integration supplied by the window adapter.
    struct RHIGLContextCallbacks
    {
        bool (*make_current)(void* window) = nullptr;
        void* (*get_proc_address)(const char* name) = nullptr;
        void (*swap_buffers)(void* window) = nullptr;
        void (*set_swap_interval)(int interval) = nullptr;
    };

    /**
     * Borrowed platform data.
     * For GLFW, native_window is a GLFWwindow*.
     * On Windows, native_platform_window additionally carries the HWND for APIs such as DXGI.
     * The platform window must outlive the backend and swapchain.
     */
    struct RHISurfaceDescriptor
    {
        RHISurfacePlatform platform = RHISurfacePlatform::GLFW;
        void* native_window = nullptr;
        void* native_platform_window = nullptr;
        void* native_display = nullptr;
        void* native_layer = nullptr;
        RHIGLContextCallbacks gl_context;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    enum class RHIPresentMode : std::uint8_t
    {
        VSync, // FIFO: Queue frames and avoid screen tearing.
        Immediate, // Present frame as soon as it's ready. Lower latency, but high risk of tearing.
        Mailbox // Takes whichever frame is ready to be presented first after the main one is done screening. NOTE: No Mailbox version for OpenGL.
    };

    struct RHISwapchainDescriptor
    {
        std::string debug_name;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        std::uint32_t image_count = 3; // Desired back-buffer count (if not chosen internally by API). Triple-buffered by default.
        RHITextureFormat color_format = RHITextureFormat::RGBA8;
        RHIPresentMode present_mode = RHIPresentMode::Immediate;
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
        bool compute = false;
        bool independent_blend = false;
        bool shader_reflection = false;
        bool gpu_fences = false;
        bool wireframe = false;
        int max_color_attachments = 0;
        int max_vertex_attributes = 0;
        int max_texture_units = 0;
        std::array<bool, static_cast<std::size_t>(RHITextureFormat::Count)> texture_formats {};

        bool supports_format(RHITextureFormat format) const
        {
            const auto index = static_cast<std::size_t>(format);
            return index < texture_formats.size() && texture_formats[index];
        }
    };
}
