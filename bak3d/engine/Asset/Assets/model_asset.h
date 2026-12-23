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

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "Asset/asset.h"
#include "Asset/asset_definitions.h"
#include "Common/resource_data.h"

struct aiNode; struct aiScene; struct aiMesh;      // assimp stays out of the header

struct ModelNode
{
    std::string name;
    glm::mat4 local_transform { 1.0f };
    std::vector<MeshAssetRef> meshes;
    std::vector<std::unique_ptr<ModelNode>> children;
};

/**
 * Asset definition for a model resource, which builds a reference tree for its mesh children.
 * Model asset just keeps general data and stats. Everything else are scene node related data.
 */
class ModelAsset : public Asset
{
public:
    ModelAsset() = default;
    ModelAsset(const std::string& path, const std::string& file_name);
    ~ModelAsset() override;

    const ModelNode* get_root_node() const { return m_root_node.get(); }
    const std::string& get_default_material_name() const { return m_default_material_name; }

    uint32_t get_vertices() const { return m_num_vertices; }
    uint32_t get_unique_edges() const { return m_num_edges; }
    uint32_t get_faces() const { return m_num_faces; }

private:
    void load_model(const std::string& path);
    void load_import_settings(const std::string& path);
    void import_materials(const aiScene* scene) const;

    // Optional "<model>.import.json" next to the model; defaults leave existing models untouched.
    float m_import_scale = 1.0f;
    bool m_restore_uv_v = false;
    std::set<std::string> m_skip_normals;
    std::unique_ptr<ModelNode> process_node(aiNode* node, const aiScene* scene);
    MeshAssetRef process_mesh(aiMesh* mesh, const aiScene* scene, int mesh_index);

    std::unique_ptr<ModelNode> m_root_node;
    std::string m_default_material_name;
    uint32_t m_num_vertices = 0;
    uint32_t m_num_edges = 0;
    uint32_t m_num_faces = 0;
};
