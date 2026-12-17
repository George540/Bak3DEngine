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

#include <string>

#include "Common/resource_data.h"
#include "Common/resource_map.h"

#include "asset_definitions.h"
#include "Assets/shader_asset.h"
#include "Assets/texture_asset.h"

/**
 * Minimal struct that holds only vertex and index data for generated default geometry.
 * Includes objects such as cube, sphere, torus, etc.
 */
struct PrimitiveMeshGeometry
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

/*
 * CPU-side asset registry that loads files into plain data and owns them.
 * Maps are keyed the same way other modules key them, so a key means the same thing in both modules.
 */
class AssetManager
{
public:
    static ResourceMap<ShaderAsset> Shaders; // key: shader name (file stem)
    static ResourceMap<TextureAsset> Textures; // key: file name ("foo.png")
    static ResourceMap<TextureAsset> Cubemaps; // key: file stem
    static ResourceMap<MaterialAsset> Materials; // key: file stem
    static ResourceMap<ModelAsset> Models; // key: file name ("suzanne.obj")
    static ResourceMap<MeshAsset> Meshes; // key: "<model>_mesh_<n>" or primitive name ("Cube")

    inline static size_t RenameRevision = 0;    // bumped on material rename so UI caches can refresh

    static void initialize();
    static void shutdown();

    static void reload_shaders(); // Re-reads shader text only. Use AssetUploader::reload_shaders() to also recompile.
    static bool rename_material(const std::string& old_key, const std::string& new_key); // file + asset map also passed through asset uploader
    

    static void add_shader (const std::string& n, ShaderAsset* s) { Shaders.insert_or_swap(n, s, [](const ShaderAsset* a) { return a && a->is_valid(); }); }
    static void add_texture (const std::string& n, TextureAsset* t) { Textures.insert_or_swap(n, t, [](const TextureAsset* a) { return a && a->is_valid(); }); }
    static void add_cubemap (const std::string& n, TextureAsset* t) { Cubemaps.insert_or_swap(n, t, [](const TextureAsset* a) { return a && a->is_valid(); }); }
    static void add_material(const std::string& n, MaterialAsset* m) { Materials.insert_or_swap(n, m, [](const MaterialAsset* a) { return a != nullptr; }); }
    static void add_model (const std::string& n, ModelAsset* m) { Models.insert_or_swap(n, m, [](const ModelAsset* a) { return a != nullptr; }); }
    static void add_mesh (const std::string& n, MeshAsset* m) { Meshes.insert_or_swap(n, m, [](const MeshAsset* a) { return a != nullptr; }); }

    static ShaderAssetRef get_shader (const std::string& n) { return Shaders.get(n); }
    static TextureAssetRef get_texture (const std::string& n) { return Textures.get(n); }
    static TextureAssetRef get_cubemap (const std::string& n) { return Cubemaps.get(n); }
    static MaterialAssetRef get_material(const std::string& n) { return Materials.get(n); }
    static ModelAssetRef get_model (const std::string& n) { return Models.get(n); }
    static MeshAssetRef get_mesh (const std::string& n) { return Meshes.get(n); }

private:
    static void initialize_shaders();
    static void initialize_textures();
    static void initialize_cubemaps();
    static void initialize_materials();
    static void initialize_models();
    static void initialize_primitives();

    AssetManager() = default;
};
