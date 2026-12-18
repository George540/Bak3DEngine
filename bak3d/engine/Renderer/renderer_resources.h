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

#include "glfw/src/internal.h"

#include "renderer_resource.h"

#include "Common/resource_data.h"
#include "Common/resource_map.h"

/**
 * Minimal struct that holds only vertex and index data for line debug geometry,
 * mostly used for debugging views for render objects.
 */
struct MeshLineDebugGeometry
{
    std::vector<glm::vec3> vertices;
    std::vector<uint32_t> indices;
};

/**
 * Renderer's resource manager
 */
class RenderResources
{
public:
    static ResourceMap<Shader> Shaders;
    static ResourceMap<Texture2D> Textures;
    static ResourceMap<Texture2D> Cubemaps;
    static ResourceMap<MaterialModule> Materials;
    static ResourceMap<PrimitiveData> Meshes;

    static void initialize_builtin_mesh_resources(); // Grid, Quad, BoundingBox, LineDebug, CircleDebug, ConeDebug, FrustumDebug, etc
    static void shutdown();

    static void upload_shader(const std::string& key_name, const ShaderDescriptor& shader_descriptor); // Failed shaders use previously uploaded version
    static void upload_texture(const std::string& key_name, const TextureDescriptor& texture_descriptor);
    static void upload_cubemap(const std::string& key_name, const CubemapDescriptor& cubemap_descriptor);
    static void upload_mesh(const std::string& key_name, const MeshDescriptor& mesh_descriptor);
    static void upload_material(const std::string& key_name, const MaterialDescriptor& material_descriptor);

    static ShaderRef get_shader(const std::string& key_name)     { return Shaders.get(key_name); }
    static TextureRef get_texture(const std::string& key_name)   { return Textures.get(key_name); }
    static TextureRef get_cubemap(const std::string& key_name)   { return Cubemaps.get(key_name); }
    static MaterialRef get_material(const std::string& key_name) { return Materials.get(key_name); }
    static MeshRef get_mesh(const std::string& key_name)         { return Meshes.get(key_name); }

    static void set_thumbnail(uint32_t source_id, GLuint gl_id);
    static GLuint get_preview(uint32_t source_id); // thumbnail, or the texture's own id; 0 if none

private:
    struct Preview
    {
        GLuint gl_id = 0;
        bool owned = false;
    };
    static std::unordered_map<uint32_t, Preview> s_previews;
};
