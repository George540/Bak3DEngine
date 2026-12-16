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

#include "resource_manager.h"

#include <filesystem>
#include <ranges>

#include "file_loader.h"
#include "model.h"
#include "shader.h"
#include "texture.h"
#include "Core/logger.h"
#include "Renderer/renderer.h"
#include "Scene/mesh_factory.h"

using namespace std;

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
}

// Instantiate static variables
ResourceMap<Shader> ResourceManager::Shaders;
ResourceMap<Texture2D> ResourceManager::Textures;
ResourceMap<Texture2D> ResourceManager::Cubemaps;
ResourceMap<MaterialAsset> ResourceManager::Materials;
ResourceMap<Model> ResourceManager::Models;
ResourceMap<PrimitiveData> ResourceManager::Meshes;

void ResourceManager::initialize()
{
    initialize_shaders();
    initialize_predefined_textures();
    initialize_predefined_cubemaps();
    initialize_predefined_materials();
    initialize_models();
    initialize_predefined_meshes();
}

void ResourceManager::reload_shaders()
{
    B3D_LOG_INFO("Reloading shaders...");
    initialize_shaders();
    B3D_LOG_INFO("Reloading shaders complete.");
}

bool ResourceManager::rename_material(const std::string& old_name, const std::string& new_name)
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
    material->set_object_name(new_name + ".json"); // matches how Asset names it at load
    Materials.rename(old_name, new_name);
    ++RenameRevision;

    B3D_LOG_INFO("Renamed material '%s' to '%s'.", old_name.c_str(), new_name.c_str());
    return true;
}

void ResourceManager::initialize_shaders()
{
    // Get directory and files
    const auto directory = BAK3D_SHADERS_DIR;
    auto vertex_shader_files = FileLoader::get_files_by_type_with_path(directory, FileType::vert);
    auto fragment_shader_files = FileLoader::get_files_by_type_with_path(directory, FileType::frag);
    auto compute_shader_files = FileLoader::get_files_by_type_with_path(directory, FileType::comp);
    auto geometry_shader_files = FileLoader::get_files_by_type_with_path(directory, FileType::geom);

    // Map shaders for lookup later
    unordered_map<string, string> vertex_shaders_map;
    for (const auto& [file_name, file_path] : vertex_shader_files)
    {
        string name = FileLoader::get_name_from_filename(file_name);
        vertex_shaders_map[name] = file_path;
    }
    unordered_map<string, string> fragment_shaders_map;
    for (const auto& [file_name, file_path] : fragment_shader_files)
    {
        string name = FileLoader::get_name_from_filename(file_name);
        fragment_shaders_map[name] = file_path;
    }
    unordered_map<string, string> geometry_shaders_map;
    for (const auto& [file_name, file_path] : geometry_shader_files)
    {
        string name = FileLoader::get_name_from_filename(file_name);
        geometry_shaders_map[name] = file_path;
    }

    unordered_map<string, string> shaders_to_match;
    vector<pair<string, string>> vertex_fragment_sources;

    // Iterate through vertex shader files
    for (const auto& [filename, filepath] : vertex_shader_files)
    {
        string vert_file_name = filename;
        string vert_path = filepath;

        string shader_name = FileLoader::get_name_from_filename(vert_file_name);

        // Combine vert and frag paths in pairs that have the same name
        if (fragment_shaders_map.contains(shader_name))
        {
            string frag_path = fragment_shaders_map[shader_name];

            vertex_fragment_sources.emplace_back(vert_path, fragment_shaders_map[shader_name]); // <vertex path, fragment path>

            ShaderStageMap shader_stage_map;
            shader_stage_map.emplace(GL_VERTEX_SHADER, vert_path);
            shader_stage_map.emplace(GL_FRAGMENT_SHADER, frag_path);
            shader_stage_map.emplace(GL_FRAGMENT_SHADER, frag_path);

            // If there is also a geometry shader, add it to the shader stages
            if (const auto geom_it = geometry_shaders_map.find(shader_name); geom_it != geometry_shaders_map.end())
            {
                shader_stage_map.emplace(GL_GEOMETRY_SHADER, geom_it->second);
            }

            Shader* new_graphics_shader = new Shader(move(shader_stage_map), shader_name);
            add_shader(shader_name, new_graphics_shader);
        }
        else
        {
            // If they don't match to anything, add vertex shader into a manually to-be-matched container
            shaders_to_match.emplace(shader_name, vert_path);
        }
    }

    // Find unmatched fragment shaders, if any, and add to the to-be-matched container
    for (const auto& [filename, filepath] : fragment_shader_files)
    {
        string frag_file_name = filename;
        string frag_path = filepath;

        string frag_name = FileLoader::get_name_from_filename(frag_file_name);

        if (!vertex_shaders_map.contains(frag_name))
        {
            shaders_to_match.emplace(frag_name, frag_path);
        }
    }

    // If shaders that did not automatically match are found, manually match them with caution!
    // NOTE: This is used so far to match post process fragment shaders with the quad.vert vertex shader.
    //       See shader files for reference.
    if (!shaders_to_match.empty())
    {
        // Past issues occured when every shader-to-match did not have stages assigned to it.
        // Create new shader stage map for each shader creation fixes this issue.
        const auto make_quad_paired_shader = [&](const std::string& fragment_name)
        {
            ShaderStageMap shader_stage_map;
            shader_stage_map.emplace(GL_VERTEX_SHADER, shaders_to_match["quad"]);
            shader_stage_map.emplace(GL_FRAGMENT_SHADER, shaders_to_match[fragment_name]);
            add_shader(fragment_name, new Shader(move(shader_stage_map), fragment_name));
        };

        make_quad_paired_shader("color_grading");
        make_quad_paired_shader("kernel_effect");
        make_quad_paired_shader("debug_view");
        make_quad_paired_shader("wboit_composite");
    }

    for (const auto& [file_name, file_path] : compute_shader_files)
    {
        ShaderStageMap shader_stage_map;
        shader_stage_map.emplace(GL_COMPUTE_SHADER, file_path);
        auto shader_name = FileLoader::get_name_from_filename(file_name);
        add_shader(shader_name, new Shader(move(shader_stage_map), shader_name));
    }

    if (Shaders.empty())
    {
        B3D_LOG_ERROR("No shaders loaded! Program will crash");
    }
    else
    {
        B3D_LOG_INFO("Successfully compiled shaders. Number of shaders compiled: %d", Shaders.size());
    }
}

void ResourceManager::initialize_predefined_textures()
{
    auto image_files = FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR), FileType::png);
    for (const auto& [file_name, file_path] : image_files)
    {
        if (file_path.contains("/skybox/"))
        {
            continue;
        }
        filesystem::path path(file_path);
        bool is_editor_texture = path.parent_path().filename() == "editor";
        add_texture(file_name, new Texture2D(file_path, file_name, is_editor_texture));
    }

    image_files = FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR), FileType::jpg);
    for (const auto& [file_name, file_path] : image_files)
    {
        if (file_path.contains("/skybox/"))
        {
            continue;
        }
        filesystem::path path(file_path);
        bool is_editor_texture = path.parent_path().filename() == "editor";
        add_texture(file_name, new Texture2D(file_path, file_name, is_editor_texture));
    }

    B3D_LOG_INFO("Successfully loaded %d textures.", Textures.size());
}

void ResourceManager::initialize_predefined_cubemaps()
{
    auto files = FileLoader::get_files_by_types_with_path(filesystem::path(BAK3D_ASSETS_DIR) / "skybox", { FileType::png, FileType::jpg });
    ranges::sort(files);

    for (const auto& [name, path] : files)
    {
        add_cubemap(name, new Texture2D(path, name, CubemapImageData{}));
    }
}


void ResourceManager::initialize_models()
{
    const auto model_files = FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR) + "/models", FileType::obj);
    for (const auto& [file_name, file_path] : model_files)
    {
        add_model(file_name, new Model(file_path, file_name));
    }
}

void ResourceManager::initialize_predefined_meshes()
{
    const auto add_geometry = [](const char* name, MeshGeometry&& g)   // binds to the prvalue, no copy
    {
        add_mesh(name, new MeshData(std::move(g.vertices), std::move(g.indices), name));
    };
    add_mesh("Grid", new GridData());
    add_mesh("Quad", new QuadData());
    add_geometry("Cube", MeshFactory::build_cube_geometry());
    add_geometry("Plane", MeshFactory::build_plane_geometry());
    add_geometry("Sphere", MeshFactory::build_sphere_geometry());
    add_geometry("Cylinder", MeshFactory::build_cylinder_geometry());
    add_geometry("Torus", MeshFactory::build_torus_geometry());

    // Debug meshes for debug geometry overlays in the scene
    const auto line_debug_geometry = MeshFactory::build_line_geometry();
    add_mesh("LineDebug", new LineData(line_debug_geometry.vertices, line_debug_geometry.indices, "LineDebug"));

    const auto line_circle_debug_geometry = MeshFactory::build_line_circle_geometry();
    add_mesh("CircleDebug", new LineData(line_circle_debug_geometry.vertices, line_circle_debug_geometry.indices, "CircleDebug"));

    const auto line_cone_debug_geometry = MeshFactory::build_line_cone_geometry();
    add_mesh("ConeDebug", new LineData(line_cone_debug_geometry.vertices, line_cone_debug_geometry.indices, "ConeDebug"));

    const auto line_frustum_debug_geometry = MeshFactory::build_line_frustum_geometry();
    add_mesh("FrustumDebug", new LineData(line_frustum_debug_geometry.vertices, line_frustum_debug_geometry.indices, "FrustumDebug"));

    Renderer::initialize_screen_quad();
}

void ResourceManager::initialize_predefined_materials()
{
    const auto model_files = FileLoader::get_files_by_type_with_path(string(BAK3D_ASSETS_DIR) + "/materials", FileType::json);
    for (const auto& [file_name, file_path] : model_files)
    {
        auto name = FileLoader::get_name_from_filename(file_name);
        add_material(name, new MaterialAsset(file_path, file_name, nullptr));
    }
}

void ResourceManager::shutdown()
{
    for (const auto& shader : Shaders.all() | views::values)
    {
        glDeleteProgram(shader->get_object_id());
    }

    Shaders.clear();
    Textures.clear();
    Models.clear();
    Materials.clear();
}
