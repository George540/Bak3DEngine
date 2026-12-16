#pragma once

#include <vector>

#include "Asset/asset.h"
#include "Common/resource_data.h"

/**
 * Asset definition for a mesh resource, loaded with assimp from a file.
 * This version of the mesh just holds identification data for the mesh itself to be generated in the Renderer.
 */
class MeshAsset : public Asset
{
public:
    MeshAsset(std::string key, const std::string& name, std::vector<Vertex> vertices, std::vector<uint32_t> indices)
        : Asset("", name), m_key(std::move(key)), m_vertices(std::move(vertices)), m_indices(std::move(indices)) {}
    ~MeshAsset() override = default;

    const std::string& get_key() const { return m_key; }
    const std::vector<Vertex>& get_vertices() const { return m_vertices; }
    const std::vector<uint32_t>& get_indices() const { return m_indices; }

private:
    std::string m_key; // ex: "suzanne_mesh_0" or "Cube". Don't confuse it with Bak3DObject::get_object_name(), where it gives the display aiMesh name.
    std::vector<Vertex> m_vertices;
    std::vector<uint32_t> m_indices;
};
