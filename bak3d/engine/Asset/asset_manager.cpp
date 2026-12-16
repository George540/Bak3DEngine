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

#include "file_loader.h"

#include "Assets/material_asset.h"
#include "Assets/mesh_asset.h"
#include "Assets/model_asset.h"
#include "Assets/shader_asset.h"
#include "Assets/texture_asset.h"

#include "Common/logger.h"
#include "Scene/mesh_factory.h"

using namespace std;

ResourceMap<ShaderAsset> AssetManager::Shaders;
ResourceMap<TextureAsset> AssetManager::Textures;
ResourceMap<TextureAsset> AssetManager::Cubemaps;
ResourceMap<MaterialAsset> AssetManager::Materials;
ResourceMap<ModelAsset> AssetManager::Models;
ResourceMap<MeshAsset> AssetManager::Meshes;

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
    for (const FileType type : { FileType::png, FileType::jpg })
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
    const auto add_geometry = [](const char* name, MeshGeometry&& g)
    {
        add_mesh(name, new MeshAsset(name, name, std::move(g.vertices), std::move(g.indices)));
    };
    add_geometry("Cube", MeshFactory::build_cube_geometry());
    add_geometry("Plane", MeshFactory::build_plane_geometry());
    add_geometry("Sphere", MeshFactory::build_sphere_geometry());
    add_geometry("Cylinder", MeshFactory::build_cylinder_geometry());
    add_geometry("Torus", MeshFactory::build_torus_geometry());
}
