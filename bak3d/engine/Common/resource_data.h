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

#include <array>
#include <span>
#include <string>
#include <unordered_map>
#include <assimp/mesh.h>
#include <glm/glm.hpp>

constexpr int MAX_BONE_INFLUENCE = 4;

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 tex_coords;
    glm::vec3 tangent;
    glm::vec3 bitangent;
    glm::vec3 color;
    bool use_diffuse_texture = true;
    bool use_specular_texture = true;
    bool use_normals_texture = true;
    int m_BoneIDs[MAX_BONE_INFLUENCE];
    float m_Weights[MAX_BONE_INFLUENCE];
    bool operator<(const Vertex& other) const
    {
        if (position != other.position)
            return position.x < other.position.x;
        if (normal != other.normal)
            return normal.x < other.normal.x;
        if (tex_coords != other.tex_coords)
            return tex_coords.x < other.tex_coords.x;
        if (tangent != other.tangent)
            return tangent.x < other.tangent.x;
        if (bitangent != other.bitangent)
            return bitangent.x < other.bitangent.x;
        if (color != other.color)
            return color.x < other.color.x;
        return false;
    }
};

struct Edge
{
    uint32_t v1_index;
    uint32_t v2_index;

    Edge(unsigned int a, unsigned int b) : v1_index(a), v2_index(b)
    {
        if (v1_index > v2_index)
        {
            std::swap(v1_index, v2_index); // Ensure consistent ordering
        }
    }

    bool operator<(const Edge& other) const
    {
        return v1_index < other.v1_index || (v1_index == other.v1_index && v2_index < other.v2_index);
    }
};

struct Face
{
    std::vector<uint32_t> indices;

    explicit Face(const aiFace& face)
    {
        for (unsigned int i = 0; i < face.mNumIndices; ++i)
        {
            indices.push_back(face.mIndices[i]);
        }
        // Sort to ensure {1, 2, 3} and {3, 1, 2} are treated as the same face
        std::ranges::sort(indices);
    }

    bool operator<(const Face& other) const
    {
        return indices < other.indices;
    }
};

enum class ShaderStage : uint8_t
{
    Vertex,
    Geometry,
    Fragment,
    Compute,
    TessControl,
    TessEval
};

enum class TextureSlotType : uint8_t
{
    None,
    Diffuse,
    Specular,
    Normal,
    Height,
    Displacement
};

struct ShaderStageSource
{
    std::string path;
    std::string source;
};

using ShaderStageSources = std::unordered_map<ShaderStage, ShaderStageSource>;

struct MaterialUniforms
{
    std::unordered_map<std::string, bool>         flag_uniforms;
    std::unordered_map<std::string, int>          int_uniforms;
    std::unordered_map<std::string, unsigned int> uint_uniforms;
    std::unordered_map<std::string, float>        float_uniforms;
    std::unordered_map<std::string, glm::vec2>    vec2_uniforms;
    std::unordered_map<std::string, glm::vec3>    vec3_uniforms;
    std::unordered_map<std::string, glm::vec4>    vec4_uniforms;
    std::unordered_map<std::string, glm::mat2>    mat2_uniforms;
    std::unordered_map<std::string, glm::mat3>    mat3_uniforms;
    std::unordered_map<std::string, glm::mat4>    mat4_uniforms;
};

/**
 * Small descriptors used to upload data from the Asset module to the Renderer
 */
struct ShaderDescriptor
{
    std::string name;
    uint32_t source_id = 0;
    ShaderStageSources stages;
};

struct TextureDescriptor
{
    std::string name;
    uint32_t source_id = 0;
    int width = 0;
    int height = 0;
    int channels = 0;
    std::span<const uint8_t> pixels;
};

struct CubemapDescriptor
{
    std::string name;
    uint32_t source_id = 0;
    int face_size = 0;
    std::array<std::span<const uint8_t>, 6> faces;
};

struct MaterialDescriptor
{
    std::string name;
    uint32_t source_id = 0;
    std::string shader_name;
    MaterialUniforms uniforms;
    std::unordered_map<TextureSlotType, std::string> textures;
};

struct MeshDescriptor
{
    std::string name;
    uint32_t source_id = 0;
    std::span<const Vertex> vertices;
    std::span<const uint32_t> indices;
};