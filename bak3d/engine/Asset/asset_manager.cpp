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

#include "asset_manager.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <ranges>
#include <glm/gtc/constants.hpp>

#include "asset_uploader.h"
#include "file_loader.h"

#include "Assets/material_asset.h"
#include "Assets/mesh_asset.h"
#include "Assets/model_asset.h"
#include "Assets/shader_asset.h"
#include "Assets/texture_asset.h"

#include "Common/logger.h"

using namespace std;

ResourceMap<ShaderAsset> AssetManager::Shaders;
ResourceMap<TextureAsset> AssetManager::Textures;
ResourceMap<TextureAsset> AssetManager::Cubemaps;
ResourceMap<MaterialAsset> AssetManager::Materials;
ResourceMap<ModelAsset> AssetManager::Models;
ResourceMap<MeshAsset> AssetManager::Meshes;

namespace
{
    // Adds one solid quad face as 4 unique vertices sharing one flat normal/tangent.
    // Corners must be passed in CCW order as seen from outside the cube to match backface culling order.
    void add_face(vector<Vertex>& verts, vector<uint32_t>& indices,
                  const glm::vec3& v0, const glm::vec3& v1,
                  const glm::vec3& v2, const glm::vec3& v3,
                  const glm::vec3& normal)
    {
        const glm::vec3 tangent = glm::normalize(v1 - v0);
        const glm::vec3 bitangent = glm::normalize(v3 - v0);
        const glm::vec3 positions[4] = { v0, v1, v2, v3 };

        const uint32_t base = static_cast<uint32_t>(verts.size());
        for (int i = 0; i < 4; ++i)
        {
            constexpr glm::vec2 uvs[4] = { {0,0}, {1,0}, {1,1}, {0,1} };
            Vertex v {};
            v.position = positions[i];
            v.normal = normal;
            v.tex_coords = uvs[i];
            v.tangent = tangent;
            v.bitangent = bitangent;
            v.color = glm::vec3(1.0f);
            verts.push_back(v);
        }

        indices.insert(indices.end(), { base, base + 2, base + 1, base + 2, base, base + 3 });
    }

    constexpr int DEBUG_CIRCLE_SEGMENTS = 64;

    // Appends a unit-radius ring at depth z as line pairs. Returns the index of its first vertex.
    uint32_t add_unit_ring(vector<glm::vec3>& vertices, vector<uint32_t>& indices, const float z)
    {
        const auto first = static_cast<uint32_t>(vertices.size());
        for (int segment = 0; segment < DEBUG_CIRCLE_SEGMENTS; ++segment)
        {
            const float angle = glm::two_pi<float>() * static_cast<float>(segment) / DEBUG_CIRCLE_SEGMENTS;
            vertices.emplace_back(cosf(angle), sinf(angle), z);
            indices.push_back(first + segment);
            indices.push_back(first + (segment + 1) % DEBUG_CIRCLE_SEGMENTS);
        }
        return first;
    }

    PrimitiveMeshGeometry build_cube_geometry()
    {
        vector<Vertex> vertices;
        vector<uint32_t> indices;
        vertices.reserve(24);
        indices.reserve(36);

        constexpr float h = 0.5f;

        add_face(vertices, indices, {h,-h,-h}, {h,-h,h}, {h,h,h}, {h,h,-h}, {1,0,0});      // +X
        add_face(vertices, indices, {-h,-h,h}, {-h,-h,-h}, {-h,h,-h}, {-h,h,h}, {-1,0,0}); // -X
        add_face(vertices, indices, {-h,h,-h}, {h,h,-h}, {h,h,h}, {-h,h,h}, {0,1,0});      // +Y
        add_face(vertices, indices, {-h,-h,h}, {h,-h,h}, {h,-h,-h}, {-h,-h,-h}, {0,-1,0}); // -Y
        add_face(vertices, indices, {h,-h,h}, {-h,-h,h}, {-h,h,h}, {h,h,h}, {0,0,1});      // +Z
        add_face(vertices, indices, {-h,-h,-h}, {h,-h,-h}, {h,h,-h}, {-h,h,-h}, {0,0,-1}); // -Z

        assert(vertices.size() == 24 && indices.size() == 36 && "Cube primitive vertex/index count invariant broken");

        return {.vertices = move(vertices), .indices = move(indices) };
    }

    PrimitiveMeshGeometry build_plane_geometry(int subdivisions = 1)
    {
        subdivisions = (glm::max)(subdivisions, 1);
        const int verts_per_side = subdivisions + 1;

        vector<Vertex> vertices;
        vector<uint32_t> indices;
        vertices.reserve(verts_per_side * verts_per_side);

        for (int z = 0; z <= subdivisions; ++z)
        {
            const float v = static_cast<float>(z) / subdivisions;
            for (int x = 0; x <= subdivisions; ++x)
            {
                const float u = static_cast<float>(x) / subdivisions;

                Vertex vert{};
                vert.position = { u - 0.5f, 0.0f, v - 0.5f };
                vert.normal = { 0.0f, 1.0f, 0.0f };
                vert.tex_coords = { u, v };
                vert.tangent = { 1.0f, 0.0f, 0.0f };
                vert.bitangent = { 0.0f, 0.0f, 1.0f };
                vert.color  = glm::vec3(1.0f);
                vertices.push_back(vert);
            }
        }

        for (int z = 0; z < subdivisions; ++z)
        {
            for (int x = 0; x < subdivisions; ++x)
            {
                const uint32_t i0 = z * verts_per_side + x;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + verts_per_side;
                const uint32_t i3 = i2 + 1;
                indices.insert(
                indices.end(),
                {
                        i0, i3, i1,
                        i0, i2, i3
                    }
                );
            }
        }

        return {.vertices = move(vertices), .indices = move(indices) };
    }

    PrimitiveMeshGeometry build_sphere_geometry(int rings = 16, int segments = 32)
    {
        rings = (glm::max)(rings, 2);
        segments = (glm::max)(segments, 3);
        const int verts_per_ring = segments + 1;

        vector<Vertex> vertices;
        vector<uint32_t> indices;
        vertices.reserve((rings + 1) * verts_per_ring);

        for (int ring = 0; ring <= rings; ++ring)
        {
            const float v = static_cast<float>(ring) / rings;
            const float phi = v * glm::pi<float>(); // 0 = top pole, pi = bottom pole
            const float sin_phi = sinf(phi);
            const float cos_phi = cosf(phi);

            for (int seg = 0; seg <= segments; ++seg)
            {
                const float u = static_cast<float>(seg) / segments;
                const float theta = u * glm::two_pi<float>();
                const float sin_theta = sinf(theta);
                const float cos_theta = cosf(theta);

                // Unit sphere: position and normal are the same vector, only differing by radius.
                const glm::vec3 normal(sin_phi * cos_theta, cos_phi, sin_phi * sin_theta);

                Vertex vert{};
                vert.position = normal * 0.5f;
                vert.normal = normal;
                vert.tex_coords = { u, 1.0f - v };
                vert.tangent = glm::normalize(glm::vec3(-sin_theta, 0.0f, cos_theta));
                vert.bitangent = glm::normalize(glm::cross(normal, vert.tangent));
                vert.color = glm::vec3(1.0f);
                vertices.push_back(vert);
            }
        }

        for (int ring = 0; ring < rings; ++ring)
        {
            for (int seg = 0; seg < segments; ++seg)
            {
                const uint32_t i0 = ring * verts_per_ring + seg;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + verts_per_ring;
                const uint32_t i3 = i2 + 1;
                indices.insert(
                indices.end(),
                {
                        i0, i1, i2,
                        i1, i3, i2
                    }
                );
            }
        }

        return {.vertices = move(vertices), .indices = move(indices) };
    }

    PrimitiveMeshGeometry build_cylinder_geometry(int segments = 16)
    {
        segments = (glm::max)(segments, 3);
        constexpr float half_height = 0.5f;
        constexpr float radius = 0.5f;
        const int side_verts_per_ring = segments + 1;

        vector<Vertex> vertices;
        vector<uint32_t> indices;

        for (int row = 0; row < 2; ++row) // 0 = bottom rim, 1 = top rim
        {
            const float y = row == 0 ? -half_height : half_height;
            for (int seg = 0; seg <= segments; ++seg)
            {
                const float u = static_cast<float>(seg) / segments;
                const float theta = u * glm::two_pi<float>();
                const float x = cosf(theta);
                const float z = sinf(theta);

                Vertex vert{};
                vert.position = { x * radius, y, z * radius };
                vert.normal = { x, 0.0f, z };
                vert.tex_coords = { u, static_cast<float>(row) };
                vert.tangent = glm::normalize(glm::vec3(-z, 0.0f, x));
                vert.bitangent = { 0.0f, 1.0f, 0.0f };
                vert.color = glm::vec3(1.0f);
                vertices.push_back(vert);
            }
        }
        for (int seg = 0; seg < segments; ++seg)
        {
            const uint32_t i0 = seg;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + side_verts_per_ring;
            const uint32_t i3 = i2 + 1;
            indices.insert(
            indices.end(),
            {
                    i0, i2, i1,
                    i1, i2, i3
                }
            );
        }

        // Flat normals
        const auto add_cap = [&](float y, const glm::vec3& normal, bool flip_winding)
        {
            const uint32_t center_index = static_cast<uint32_t>(vertices.size());
            Vertex center{};
            center.position = { 0.0f, y, 0.0f };
            center.normal = normal;
            center.tex_coords = { 0.5f, 0.5f };
            center.tangent = { 1.0f, 0.0f, 0.0f };
            center.bitangent = { 0.0f, 0.0f, 1.0f };
            center.color = glm::vec3(1.0f);
            vertices.push_back(center);

            const uint32_t first_rim = center_index + 1;
            for (int seg = 0; seg <= segments; ++seg)
            {
                const float u = static_cast<float>(seg) / segments;
                const float theta = u * glm::two_pi<float>();
                const float x = cosf(theta);
                const float z = sinf(theta);

                Vertex vert{};
                vert.position = { x * radius, y, z * radius };
                vert.normal = normal;
                vert.tex_coords = { x * 0.5f + 0.5f, z * 0.5f + 0.5f }; // planar cap projection
                vert.tangent = { 1.0f, 0.0f, 0.0f };
                vert.bitangent = { 0.0f, 0.0f, 1.0f };
                vert.color = glm::vec3(1.0f);
                vertices.push_back(vert);
            }

            for (int seg = 0; seg < segments; ++seg)
            {
                const uint32_t rim0 = first_rim + seg;
                const uint32_t rim1 = rim0 + 1;
                if (flip_winding)
                {
                    indices.insert(indices.end(), { center_index, rim1, rim0 });
                }
                else
                {
                    indices.insert(indices.end(), { center_index, rim0, rim1 });
                }
            }
        };

        add_cap(-half_height, { 0.0f, -1.0f, 0.0f }, false);
        add_cap( half_height, { 0.0f,  1.0f, 0.0f }, true);

        return {.vertices = move(vertices), .indices = move(indices) };
    }

    PrimitiveMeshGeometry build_torus_geometry(int major_segments = 16, int minor_segments = 8, float minor_radius = 0.25f)
    {
        major_segments = (glm::max)(major_segments, 3);
        minor_segments = (glm::max)(minor_segments, 3);
        const int verts_per_ring = minor_segments + 1;

        vector<Vertex> vertices;
        vector<uint32_t> indices;
        vertices.reserve((major_segments + 1) * verts_per_ring);

        for (int major = 0; major <= major_segments; ++major)
        {
            constexpr float major_radius = 0.5f;
            const float u = static_cast<float>(major) / major_segments;
            const float theta = u * glm::two_pi<float>(); // angle around the main ring
            const float cos_theta = cosf(theta);
            const float sin_theta = sinf(theta);

            // Point on the tube's own centerline for this angle around the main ring
            const glm::vec3 ring_center(cos_theta * major_radius, 0.0f, sin_theta * major_radius);

            for (int minor = 0; minor <= minor_segments; ++minor)
            {
                const float v = static_cast<float>(minor) / minor_segments;
                const float phi = v * glm::two_pi<float>(); // angle around the tube's cross-section
                const float cos_phi = cosf(phi);
                const float sin_phi = sinf(phi);

                // Points outward from the tube's centerline, not the torus's origin
                const glm::vec3 normal(cos_theta * cos_phi, sin_phi, sin_theta * cos_phi);

                Vertex vert{};
                vert.position = ring_center + normal * minor_radius;
                vert.normal = normal;
                vert.tex_coords = { u, v };
                vert.tangent = glm::normalize(glm::vec3(-sin_theta, 0.0f, cos_theta));
                vert.bitangent = glm::normalize(glm::cross(normal, vert.tangent));
                vert.color = glm::vec3(1.0f);
                vertices.push_back(vert);
            }
        }

        for (int major = 0; major < major_segments; ++major)
        {
            for (int minor = 0; minor < minor_segments; ++minor)
            {
                const uint32_t i0 = major * verts_per_ring + minor;
                const uint32_t i1 = i0 + 1;
                const uint32_t i2 = i0 + verts_per_ring;
                const uint32_t i3 = i2 + 1;
                indices.insert(
             indices.end(),
                {
                        i0, i1, i2,
                        i1, i3, i2
                    }
                );
            }
        }

        return { .vertices = move(vertices), .indices = move(indices) };
    }
}

void AssetManager::initialize()
{
    // WARNING: Their order matters, since some of them are dependent on one another.
    //          For example, materials need a shader reference, models need mesh references, etc.
    initialize_shaders();
    initialize_textures();
    initialize_cubemaps();
    initialize_materials();
    initialize_models();
    initialize_primitives();

    // For Renderer connection: Upload all assets to the Renderer's Resource Manager
    AssetUploader::upload_all();
}

void AssetManager::shutdown()
{
    Models.clear();
    Meshes.clear();
    Materials.clear();
    Textures.clear();
    Cubemaps.clear();
    Shaders.clear();
}

void AssetManager::reload_shaders()
{
    B3D_LOG_INFO("Reloading shader sources...");
    initialize_shaders();
}

bool AssetManager::rename_material(const string& old_name, const string& new_name)
{
    const bool valid_name = !new_name.empty() && ranges::all_of(new_name, [](const unsigned char c) { return isalnum(c) || c == '_' || c == '-'; });
    if (!valid_name)
    {
        B3D_LOG_WARNING("Invalid material name '%s'. Use letters, digits, '_' or '-'.", new_name.c_str());
        return false;
    }
    if (Materials.contains(new_name))
    {
        B3D_LOG_WARNING("A material named '%s' already exists.", new_name.c_str());
        return false;
    }
    if (!Materials.contains(old_name))
    {
        return false;
    }

    const MaterialAssetRef material = Materials.get(old_name);
    if (!material || material->is_default())
    {
        return false;
    }

    const filesystem::path old_path(material->get_path());
    const filesystem::path new_path = old_path.parent_path() / (new_name + ".json");
    if (filesystem::exists(old_path))
    {
        error_code error;
        filesystem::rename(old_path, new_path, error);
        if (error)
        {
            B3D_LOG_ERROR("Could not rename material file: %s", error.message().c_str());
            return false;
        }
    }

    material->set_path(new_path.generic_string());
    material->set_file_name(new_name + ".json");
    material->set_object_name(new_name + ".json");
    Materials.rename(old_name, new_name);
    ++RenameRevision;
    
    B3D_LOG_INFO("Renamed material '%s' to '%s'.", old_name.c_str(), new_name.c_str());
    return true;
}

void AssetManager::initialize_shaders()
{
    const auto directory = BAK3D_SHADERS_DIR;

    const auto index = [&](const FileType type)
    {
        unordered_map<string, string> map;
        for (const auto& [file_name, path] : FileLoader::get_files_by_type_with_path(directory, type))
        {
            map[FileLoader::get_name_from_filename(file_name)] = path;
        }
        return map;
    };
    const auto vertex = index(FileType::vert);
    const auto fragment = index(FileType::frag);
    const auto geometry = index(FileType::geom);
    const auto compute = index(FileType::comp);

    // 1. vert + frag with the same name (and optional geom)
    for (const auto& [name, vert_path] : vertex)
    {
        const auto frag_it = fragment.find(name);
        if (frag_it == fragment.end())
        {
            continue;
        }

        ShaderStagePaths stages;
        stages[ShaderStage::Vertex] = vert_path;
        stages[ShaderStage::Fragment] = frag_it->second;
        if (const auto geom_it = geometry.find(name); geom_it != geometry.end())
        {
            stages[ShaderStage::Geometry] = geom_it->second;
        }
        add_shader(name, new ShaderAsset(stages, name));
    }

    // 2. Fullscreen post-process fragments have no vertex shader of their own, so pair with quad.vert
    constexpr array QUAD_PAIRED = { "color_grading", "kernel_effect", "debug_view", "wboit_composite" };
    if (const auto quad_it = vertex.find("quad"); quad_it != vertex.end())
    {
        for (const char* name : QUAD_PAIRED)
        {
            if (const auto frag_it = fragment.find(name); frag_it != fragment.end())
            {
                ShaderStagePaths stages;
                stages[ShaderStage::Vertex] = quad_it->second;
                stages[ShaderStage::Fragment] = frag_it->second;
                add_shader(name, new ShaderAsset(stages, name));
            }
            else
            {
                B3D_LOG_ERROR("Post-process fragment shader '%s' not found.", name);
            }
        }
    }
    else
    {
        B3D_LOG_ERROR("quad.vert not found: post-process shaders cannot be paired.");
    }

    // 3. Compute shaders stand alone
    for (const auto& [name, path] : compute)
    {
        ShaderStagePaths stages;
        stages[ShaderStage::Compute] = path;
        add_shader(name, new ShaderAsset(stages, name));
    }

    B3D_LOG_INFO("Loaded %zu shader sources.", Shaders.size());
}

void AssetManager::initialize_textures()
{
    for (const FileType type : { FileType::png, FileType::jpg, FileType::tga })
    {
        for (const auto& [file_name, file_path] : FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR), type))
        {
            if (file_path.contains("/skybox/"))
            {
                continue;
            }
            const bool is_editor = filesystem::path(file_path).parent_path().filename() == "editor";
            add_texture(file_name, new TextureAsset(file_path, file_name, is_editor ? TextureKind::Editor : TextureKind::Image));
        }
    }

    B3D_LOG_INFO("Loaded %zu textures.", Textures.size());
}

void AssetManager::initialize_cubemaps()
{
    auto files = FileLoader::get_files_by_types_with_path(filesystem::path(BAK3D_ASSETS_DIR) / "skybox", { FileType::png, FileType::jpg });
    ranges::sort(files);
    for (const auto& [name, path] : files)
    {
        add_cubemap(name, new TextureAsset(path, name, TextureKind::Cubemap));
    }
}

void AssetManager::initialize_materials()
{
    for (const auto& [file_name, file_path] : FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR) + "/materials", FileType::json))
    {
        add_material(FileLoader::get_name_from_filename(file_name), new MaterialAsset(file_path, file_name));
    }
}

void AssetManager::initialize_models()
{
    for (const auto& [file_name, file_path] : FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR) + "/models", FileType::obj))
    {
        add_model(file_name, new ModelAsset(file_path, file_name)); // Model::process_mesh registers its MeshAssets via add_mesh()
    }
}

void AssetManager::initialize_primitives()
{
    const auto add_geometry = [](const char* name, PrimitiveMeshGeometry&& g)
    {
        add_mesh(name, new MeshAsset(name, name, std::move(g.vertices), std::move(g.indices)));
    };
    add_geometry("Cube", build_cube_geometry());
    add_geometry("Plane", build_plane_geometry());
    add_geometry("Sphere", build_sphere_geometry());
    add_geometry("Cylinder", build_cylinder_geometry());
    add_geometry("Torus", build_torus_geometry());
}
