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

#include "renderer_resources.h"

#include <ranges>
#include <glm/gtc/constants.hpp>

#include "Resources/material.h"
#include "Resources/mesh_data.h"
#include "Resources/shader.h"
#include "Resources/texture.h"

using namespace std;

ResourceMap<Shader> RenderResources::Shaders{};
ResourceMap<Texture2D> RenderResources::Textures{};
ResourceMap<Texture2D> RenderResources::Cubemaps{};
ResourceMap<MaterialModule> RenderResources::Materials{};
ResourceMap<PrimitiveData> RenderResources::Meshes{};
unordered_map<uint32_t, RenderResources::Preview> RenderResources::s_previews{};

namespace
{
    constexpr int DEBUG_CIRCLE_SEGMENTS = 32;

    GLuint add_unit_ring(vector<glm::vec3>& vertices, vector<GLuint>& indices, const float z)
    {
        const auto first = static_cast<GLuint>(vertices.size());
        for (int s = 0; s < DEBUG_CIRCLE_SEGMENTS; ++s)
        {
            const float angle = glm::two_pi<float>() * static_cast<float>(s) / DEBUG_CIRCLE_SEGMENTS;
            vertices.emplace_back(cosf(angle), sinf(angle), z);
            indices.push_back(first + s);
            indices.push_back(first + (s + 1) % DEBUG_CIRCLE_SEGMENTS);
        }
        return first;
    }

    MeshLineDebugGeometry build_line_geometry()
    {
        return { .vertices = LINE_VERTICES, .indices = LINE_INDICES };
    }

    MeshLineDebugGeometry build_line_circle_geometry()
    {
        vector<glm::vec3> vertices;
        vector<uint32_t> indices;

        add_unit_ring(vertices, indices, 0.0f); // No depth, all vertices are coplanar

        return { .vertices = move(vertices), .indices = move(indices) };
    }

    MeshLineDebugGeometry build_line_cone_geometry()
    {
        vector<glm::vec3> vertices;
        vector<uint32_t> indices;

        const uint32_t rim = add_unit_ring(vertices, indices, -1.0f);
        const auto apex_index = static_cast<uint32_t>(vertices.size());
        vertices.emplace_back(0.0f, 0.0f, 0.0f);
        for (int corner_point = 0; corner_point < 4; ++corner_point)
        {
            indices.push_back(apex_index);
            indices.push_back(rim + corner_point * DEBUG_CIRCLE_SEGMENTS / 4);
        }

        return { .vertices = move(vertices), .indices = move(indices) };
    }

    MeshLineDebugGeometry build_line_frustum_geometry()
    {
        // Vertices construct a frustum that looks like this <| (5 points total).
        vector<glm::vec3> vertices = { {0,0,0}, {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1} };
        // Set up a rectangle and then connect them all to the main point in the camera's position
        vector<uint32_t> indices = { 1,2, 2,3, 3,4, 4,1, 0,1, 0,2, 0,3, 0,4 };
        return { .vertices = std::move(vertices), .indices = std::move(indices) };
    }
}

static bool force_accept()
{
    return GlobalSettings::get_global_setting_value<bool>(GlobalSettingOption::Resources_ForceFail);
}

void RenderResources::upload_shader(const std::string& k, const ShaderDescriptor& shader_descriptor)
{
    Shaders.insert_or_swap(k, new Shader(shader_descriptor), [](const Shader* s) { return s->is_shader_compiled(); });
}

void RenderResources::upload_texture(const std::string& k, const TextureDescriptor& texture_descriptor)
{
    Textures.insert_or_swap(k, new Texture2D(texture_descriptor), [](const Texture2D* t) { return t->get_texture_id() != 0; });
    if (Textures.contains(k))
    {
        s_previews[texture_descriptor.source_id] = { Textures.get(k)->get_preview_id(), false };
    }
}

void RenderResources::upload_cubemap(const std::string& key_name, const CubemapDescriptor& cubemap_descriptor)
{
    Cubemaps.insert_or_swap(key_name, new Texture2D(cubemap_descriptor), [](const Texture2D* t) { return t->get_texture_id() != 0; });
    if (Cubemaps.contains(key_name))
    {
        s_previews[cubemap_descriptor.source_id] = { Cubemaps.get(key_name)->get_preview_id(), false };
    }
}

void RenderResources::upload_mesh(const std::string& key_name, const MeshDescriptor& mesh_descriptor)
{
    Meshes.insert_or_swap(key_name, new MeshData(mesh_descriptor), [](const PrimitiveData* mesh) { return mesh != nullptr; });
}

void RenderResources::upload_material(const std::string& k, const MaterialDescriptor& material_descriptor)
{
    if (Materials.contains(k))
    {
        Materials.get(k)->update_from(material_descriptor);
    }
    else
    {
        Materials.insert_or_swap(k, new MaterialModule(material_descriptor), [](const MaterialModule*) { return true; });
    }
}

void RenderResources::set_thumbnail(const uint32_t id, const GLuint gl)
{
    if (const auto it = s_previews.find(id); it != s_previews.end() && it->second.owned)
    {
        glDeleteTextures(1, &it->second.gl_id);
    }
    s_previews[id] = { gl, true };
}

GLuint RenderResources::get_preview(const uint32_t id)
{
    const auto it = s_previews.find(id);
    return it == s_previews.end() ? 0 : it->second.gl_id;
}

void RenderResources::initialize_builtin_mesh_resources()
{
    const auto add_geometry = [](const char* n, PrimitiveData* m)
    {
        Meshes.insert_or_swap(n, m, [](const PrimitiveData* p) { return p != nullptr; });
    };

    add_geometry("Grid", new GridData());
    add_geometry("Quad", new QuadData());
    add_geometry("BoundingBox", new BoundingBoxData());

    const auto line_debug_geometry = build_line_geometry();
    add_geometry("LineDebug", new LineData(line_debug_geometry.vertices, line_debug_geometry.indices, "LineDebug"));
    
    const auto line_circle_debug_geometry = build_line_circle_geometry();
    add_geometry("CircleDebug", new LineData(line_circle_debug_geometry.vertices, line_circle_debug_geometry.indices, "CircleDebug"));

    const auto line_cone_debug_geometry = build_line_cone_geometry();
    add_geometry("ConeDebug", new LineData(line_cone_debug_geometry.vertices, line_cone_debug_geometry.indices, "ConeDebug"));

    const auto line_frustum_debug_geometry = build_line_frustum_geometry();
    add_geometry("FrustumDebug", new LineData(line_frustum_debug_geometry.vertices, line_frustum_debug_geometry.indices, "FrustumDebug"));
}

void RenderResources::shutdown()
{
    for (auto& [gl_id, owned] : s_previews | std::views::values)
    {
        if (owned)
        {
            glDeleteTextures(1, &gl_id);
        }
    }
    s_previews.clear();
    Materials.clear();
    Meshes.clear();
    Textures.clear();
    Cubemaps.clear();
    Shaders.clear();
}
