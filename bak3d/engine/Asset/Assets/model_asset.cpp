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

#include "model_asset.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <json.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "material_asset.h"
#include "mesh_asset.h"
#include "Asset/asset_manager.h"
#include "Asset/file_loader.h"
#include "Common/logger.h"

using namespace std;

namespace
{
	set<Vertex> m_unique_vertices;
	set<Edge> m_unique_edges;
	set<Face> m_unique_faces;

	// Same key for generating a material and for looking it up per mesh.
	string material_key(const string& model, const aiMaterial* material)
	{
		string name = material->GetName().C_Str();
		ranges::replace_if(name, [](const unsigned char ch) { return !isalnum(ch) && ch != '_' && ch != '-'; }, '_');
		return model + "_" + name;
	}

	// .mtl paths are relative. Texture asset are keyed by bare file name.
	string texture_key(const aiMaterial* material, const aiTextureType type)
	{
		aiString path;
		if (material->GetTexture(type, 0, &path) != AI_SUCCESS)
		{
			return {};
		}

		string file = path.C_Str();
		ranges::replace(file, '\\', '/');
		return filesystem::path(file).filename().generic_string();
	}
}

ModelAsset::ModelAsset(const std::string& path, const std::string& file_name)
    : Asset(path, file_name)
{
    m_object_name = FileLoader::get_name_from_filename(m_object_name);
    load_model(path);
    m_num_vertices = static_cast<uint32_t>(m_unique_vertices.size());
    m_num_edges = static_cast<uint32_t>(m_unique_edges.size());
    m_num_faces = static_cast<uint32_t>(m_unique_faces.size());
    m_unique_vertices.clear(); m_unique_edges.clear(); m_unique_faces.clear();
    m_default_material_name = m_object_name + "_material";    // was make_material_slot() + set_current_material()
}

void ModelAsset::load_import_settings(const std::string& path)
{
	ifstream file(filesystem::path(path).replace_extension(".import.json"));
	if (!file)
	{
		return;
	}

	const auto settings = nlohmann::json::parse(file, nullptr, false);
	if (settings.is_discarded())
	{
		B3D_LOG_WARNING("Invalid import settings for %s", path.c_str());
		return;
	}

	m_import_scale = settings.value("scale", 1.0f);
	m_restore_uv_v = settings.value("restore_uv_v", false);
	m_skip_normals = settings.value("skip_normals", set<string>{});
}

void ModelAsset::import_materials(const aiScene* scene) const
{
	if (AssetManager::Materials.contains(m_object_name + "_material"))
	{
		return;
	}

	const filesystem::path directory = filesystem::path(BAK3D_ASSETS_DIR) / "materials";
	ifstream template_file(directory / "default_material.json");
	if (!template_file)
	{
		return;
	}

	const auto base = nlohmann::ordered_json::parse(template_file);

	for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
	{
		const aiMaterial* source = scene->mMaterials[i];
		const string key = material_key(m_object_name, source);
		if (AssetManager::Materials.contains(key))
		{
			continue; // never overwrite the user's edits
		}

		auto json = base;
		json["is_default"] = false;
		auto& uniforms = json["uniforms"];

		const auto assign = [&](const string& slot, const string& texture)
		{
			if (!AssetManager::Textures.contains(texture)) return false;
			uniforms["material.use_" + slot + "_texture"]["value"] = true;
			uniforms["material." + slot + "_texture"] = { {"type", "sampler2D"}, {"classification", "texture"}, {"is_hidden", false}, {"value", texture} };
			return true;
		};

		assign("diffuse", texture_key(source, aiTextureType_DIFFUSE));
		assign("specular", texture_key(source, aiTextureType_SPECULAR));

		// Exporters disagree on the normal map keyword: norm / map_Bump / map_Disp.
		for (const aiTextureType type : { aiTextureType_NORMALS, aiTextureType_HEIGHT, aiTextureType_DISPLACEMENT })
		{
			const string texture = texture_key(source, type);
			if (!m_skip_normals.contains(texture) && assign("normal", texture))
			{
				break;
			}
		}

		// map_d marks a cutout; the mask itself is read from the diffuse alpha.
		uniforms["material.use_alpha_test"]["value"] = !texture_key(source, aiTextureType_OPACITY).empty();

		aiColor3D kd(0.5f, 0.5f, 0.5f);
		source->Get(AI_MATKEY_COLOR_DIFFUSE, kd);
		uniforms["material.surface_parameters"]["value"] = { kd.r, kd.r, 0.1f, 16.0f };

		const filesystem::path file_path = directory / (key + ".json");
		{
			ofstream out(file_path);
			if (!out)
			{
				B3D_LOG_WARNING("Could not write material %s", key.c_str());
				continue;
			}
			out << json.dump(4);
		}

		AssetManager::add_material(key, new MaterialAsset(file_path.generic_string(), key + ".json"));
	}
}

ModelAsset::~ModelAsset()
{
    B3D_LOG_INFO("Model %s data safely deleted", m_object_name.c_str());
}

void ModelAsset::load_model(std::string const& path)
{
	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate
														| aiProcess_GenSmoothNormals
														| aiProcess_FlipUVs
														| aiProcess_CalcTangentSpace
														| aiProcess_JoinIdenticalVertices
														| aiProcess_SortByPType
														| aiProcess_FindInvalidData);

	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) //if it's not zero
	{
		B3D_LOG_ERROR("Assimp error: %s", importer.GetErrorString());
		return;
	}

	B3D_LOG_INFO("Loading model with name %s", m_file_name.c_str());

	load_import_settings(path);
	import_materials(scene);

	m_root_node = process_node(scene->mRootNode, scene);
}

// processes a node in a recursive fashion. Processes each individual mesh located at the node and repeats this process on its children nodes (if any).
unique_ptr<ModelNode> ModelAsset::process_node(aiNode* node, const aiScene* scene)
{
	auto model_node = make_unique<ModelNode>();
	model_node->name = node->mName.C_Str();

	const aiMatrix4x4& transform = node->mTransformation;
	model_node->local_transform = glm::mat4(
		transform.a1, transform.b1, transform.c1, transform.d1,
		transform.a2, transform.b2, transform.c2, transform.d2,
		transform.a3, transform.b3, transform.c3, transform.d3,
		transform.a4, transform.b4, transform.c4, transform.d4);

	// Handle all cases of referenced meshes, whether is itself or children
	for (uint32_t i = 0; i < node->mNumMeshes; ++i)
	{
		aiMesh* ai_mesh = scene->mMeshes[node->mMeshes[i]];
		model_node->meshes.push_back(process_mesh(ai_mesh, scene, node->mMeshes[i]));
	}

	for (uint32_t i = 0; i < node->mNumChildren; ++i)
	{
		model_node->children.push_back(process_node(node->mChildren[i], scene));
	}

	return model_node;
}

MeshAssetRef ModelAsset::process_mesh(aiMesh* mesh, const aiScene* scene, const int mesh_index)
{
	// data to fill
	vector<Vertex> vertices;
	vector<uint32_t> indices;
	vector<string> textures;

	// walk through each of the mesh's vertices
	for (unsigned int i = 0; i < mesh->mNumVertices; i++)
	{
		Vertex vertex{};
		glm::vec3 vector; // temp glm::vec3 vector for parsing data to Assimp using the vertex payload

		// positions
		vector.x = mesh->mVertices[i].x;
		vector.y = mesh->mVertices[i].y;
		vector.z = mesh->mVertices[i].z;
		vertex.position = vector * m_import_scale;

		// normals
		if (mesh->HasNormals())
		{
			vector.x = mesh->mNormals[i].x;
			vector.y = mesh->mNormals[i].y;
			vector.z = mesh->mNormals[i].z;
			vertex.normal = vector;
		}

		// texture coordinates
		if (mesh->mTextureCoords[0]) // does the mesh contain texture coordinates?
		{
			// a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't 
			// use models where a vertex can have multiple texture coordinates so we always take the first set (0).
			glm::vec2 vec;
			
			vec.x = mesh->mTextureCoords[0][i].x;
			vec.y = mesh->mTextureCoords[0][i].y;
			// Undoes aiProcess_FlipUVs for standard assets; tangents are deliberately left as computed.
			if (m_restore_uv_v) vec.y = 1.0f - vec.y;
			vertex.tex_coords = vec;

			// tangent
			vector.x = mesh->mTangents[i].x;
			vector.y = mesh->mTangents[i].y;
			vector.z = mesh->mTangents[i].z;
			vertex.tangent = vector;

			// bitangent
			vector.x = mesh->mBitangents[i].x;
			vector.y = mesh->mBitangents[i].y;
			vector.z = mesh->mBitangents[i].z;
			vertex.bitangent = vector;
		}
		else
		{
			vertex.tex_coords = glm::vec2(0.0f, 0.0f);
		}

		if (scene->mNumMaterials > mesh->mMaterialIndex)
		{
			const auto& mat = scene->mMaterials[mesh->mMaterialIndex];
			aiColor4D diffuse;
			aiColor4D specular;
			aiColor4D normals;

			// Check if diffuse texture exists
			if (AI_SUCCESS == aiGetMaterialColor(mat, AI_MATKEY_COLOR_DIFFUSE, &diffuse))
			{
				vertex.color = glm::vec4(diffuse.r, diffuse.g, diffuse.b, diffuse.a);
			}
			else
			{
				vertex.color = glm::vec4(1.0f, 0.75f, 0.796f, 1.0f);
			}

			// Check if specular texture exists
			if (AI_SUCCESS == aiGetMaterialColor(mat, AI_MATKEY_COLOR_SPECULAR, &specular))
			{
				vertex.color = glm::vec4(specular.r, specular.g, specular.b, specular.a);
			}
		}

		m_unique_vertices.insert(vertex);
		vertices.push_back(vertex);
	}

	// now walk through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex indices.
	for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
	{
		auto face = mesh->mFaces[i];

		Face unique_face(face);

		// Insert into set (returns a pair; second is true if newly inserted)
		auto result = m_unique_faces.insert(unique_face);

		// Retrieve all indices of the face and store them in the indices vector
		for (unsigned int j = 0; j < face.mNumIndices; ++j)
		{
			assert(face.mIndices[j] < mesh->mNumVertices);
			indices.push_back(face.mIndices[j]);
			uint32_t v1 = face.mIndices[j];
			uint32_t v2 = face.mIndices[(j + 1) % face.mNumIndices];
			m_unique_edges.insert(Edge(v1, v2));
		}
	}

	// Return a mesh object created from the extracted mesh data
	const std::string key = m_object_name + "_mesh_" + std::to_string(mesh_index);
	auto* mesh_asset = new MeshAsset(key, mesh->mName.C_Str(), std::move(vertices), std::move(indices));
	mesh_asset->set_material_name(material_key(m_object_name, scene->mMaterials[mesh->mMaterialIndex]));
	AssetManager::add_mesh(key, mesh_asset);
	return AssetManager::get_mesh(key);
}
