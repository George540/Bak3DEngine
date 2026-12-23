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
    const std::string& get_material_name() const { return m_material_name; }
    void set_material_name(std::string name) { m_material_name = std::move(name); }

private:
    std::string m_key; // ex: "suzanne_mesh_0" or "Cube". Don't confuse it with Bak3DObject::get_object_name(), where it gives the display aiMesh name.
    std::vector<Vertex> m_vertices;
    std::vector<uint32_t> m_indices;
    std::string m_material_name; // "<model>_<mtl material>", empty for primitives
};
