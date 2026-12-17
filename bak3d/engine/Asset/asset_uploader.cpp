#include "asset_uploader.h"

#include <ranges>

#include "Assets/texture_asset.h"
#include "Core/renderer_adapter.h"

using namespace std;

void AssetUploader::upload_all()
{
    upload_shaders();
    for (const auto& [key_name, texture_asset] : AssetManager::Textures.all())
    {
        if (texture_asset->is_valid())
        {
            RenderResources::upload_texture(key_name, RendererAdapter::make_texture_descriptor(*texture_asset));
        }
    }
    for (const auto& [key_name, texture_asset] : AssetManager::Cubemaps.all())
    {
        if (texture_asset->is_valid())
        {
            RenderResources::upload_cubemap(key_name, RendererAdapter::make_cubemap_descriptor(*texture_asset));
        }
    }
    for (const auto& [key_name, mesh_asset] : AssetManager::Meshes.all())
    {
        RenderResources::upload_mesh(key_name, RendererAdapter::make_mesh_descriptor(*mesh_asset));
    }
    for (const auto& k : AssetManager::Materials.all() | std::views::keys)
    {
        upload_material(k);
    }
}

void AssetUploader::upload_shaders()
{
    for (const auto& [key_name, shader_asset] : AssetManager::Shaders.all())
    {
        RenderResources::upload_shader(key_name, RendererAdapter::make_shader_descriptor(*shader_asset));
    }
}

void AssetUploader::upload_material(const std::string& key_name)
{
    if (!AssetManager::Materials.contains(key_name))
    {
        B3D_LOG_WARNING("upload_material: no material asset named '%s'.", key_name.c_str());
        return;
    }
    RenderResources::upload_material(key_name, RendererAdapter::make_material_descriptor(*AssetManager::Materials.get(key_name)));
}

void AssetUploader::reload_shaders()
{
    AssetManager::reload_shaders();
    upload_shaders();
}

bool AssetUploader::rename_material(const std::string& old_name, const std::string& new_name)
{
    if (!AssetManager::rename_material(old_name, new_name))
    {
        return false;
    }

    RenderResources::Materials.rename(old_name, new_name);
    return true;
}
