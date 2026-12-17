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

#include <map>
#include <ranges>

#include "Core/renderer_adapter.h"

#include "Asset/Assets/model_asset.h"
#include "Objects/advanced_particle_system.h"
#include "Objects/camera.h"
#include "Objects/light.h"
#include "Objects/mesh.h"
#include "Objects/renderable_object.h"
#include "Objects/Particle/particle_system.h"

using namespace std;

struct SceneStats
{
	int lights_total = 0;
	int lights_active = 0;
	int lights_visible = 0;

	int meshes_total = 0;
	int meshes_active = 0;
	int meshes_visible = 0;

	int particle_systems_total = 0;
	int particle_systems_active = 0;
	int particle_systems_visible = 0;
	int particle_systems_emitters_total = 0;
	int particle_systems_emitters_active = 0;
	int particle_systems_emitters_visible = 0;
	int particle_systems_particles_total = 0;
};

/*
 * This is the class that contains all the scene's data. Runs in the main loop of the project.
 */
class Scene
{
public:
	Scene(bool is_preview_scene = false);
	~Scene();

	// Only in editor-related contexts. No need for destroy since they live as long as their owning scene.
	template<typename T, typename... Args>
	T* instantiate_editor(Args&&... args) // editor-only entities (editor camera, gizmos, grid, ...)
	{
			static_assert(std::is_base_of_v<SceneObject, T>, "SceneObject-derived type required.");
			auto owned = std::make_unique<T>(std::forward<Args>(args)...);
			T* raw = owned.get();
			raw->m_is_editor_only = true;
			m_editor_root->add_child(std::move(owned));
			register_object(raw);
			return raw;
	}

	template<typename T, typename... Args>
	T* instantiate(SceneObject* parent, Args&&... args)
	{
		static_assert(std::is_base_of_v<SceneObject, T>, "instantiate<T>() requires a SceneObject-derived type.");
		static_assert(!std::is_same_v<T, SceneObject>, "instantiate<SceneObject>() is not allowed.");

		auto owned = std::make_unique<T>(std::forward<Args>(args)...);

		T* raw = owned.get();

		SceneObject* attach_point = parent ? parent : m_root.get();

		assert(attach_point);

		// Scene graph becomes the owner
		attach_point->add_child(std::move(owned));

		// All indexes are non-owning
		register_object(raw);

		return raw;
	}

	template<typename T>
	void destroy(T* object)
	{
		static_assert(std::is_base_of_v<SceneObject, T>, "destroy<T>() requires a SceneObject-derived type.");
		static_assert(!std::is_const_v<T>, "destroy<T>() cannot be called on a const object pointer.");

		if (!object)
		{
			return;
		}

		// Unregister the entire subtree.
		// Avoid skipped/dangling children by snapshotting the children as raw pointers.
		vector<SceneObject*> children_snapshot;
		children_snapshot.reserve(object->children.size());
		for (const auto& child : object->children)
		{
			children_snapshot.push_back(child.get());
		}
		for (SceneObject* child : children_snapshot)
		{
			destroy(child);
		}

		// Remove this object from all non-owning indexes
		unregister_object(object);

		// Remove the owning unique_ptr from the parent
		if (SceneObject* parent = object->parent)
		{
			std::erase_if(parent->children, [object](const std::unique_ptr<SceneObject>& child)
			{
				return child.get() == object;
			});
		}
	}

	ModelNodeObject* instantiate_model(const ModelAssetRef& model, SceneObject* parent = nullptr, glm::vec3 position = glm::vec3(0.0f));

	SceneObject* get_editor_root() const { return m_editor_root.get(); }
	SceneObject* get_root() const { return m_root.get(); }

	void set_current_camera(Camera* camera) { m_current_editor_camera = camera; }
	Camera* get_current_editor_camera() const { return m_current_editor_camera; }
	
	std::vector<SceneObject*> get_all_objects_of_type(SceneObjectType type);
	SceneObject* get_object_in_scene(SceneObjectType type, int index = 0);
	SceneObject* get_selected_scene_object() const { return m_selected_scene_object; }
	void set_selected_scene_object(SceneObject* object) { m_selected_scene_object = object; }

	glm::vec3 process_spawn_position() const;

	std::vector<Camera*>& get_all_cameras() { return m_cameras; }
	std::vector<Light*>& get_all_lights() { return m_lights; }
	std::vector<Mesh*>& get_all_meshes() { return m_meshes; }
	std::vector<RenderableObject*> get_all_debug_geometry() { return m_debug_geometry; }
	std::vector<ParticleSystem*>& get_all_particle_systems() { return m_particle_systems; }
	std::vector<AdvancedParticleSystem*>& get_all_advanced_particle_systems() { return m_advanced_particle_systems; }

	void capture_all_asset_previews();
	void capture_model_preview(const ModelAssetRef& model);
	void capture_material_preview(const MaterialRef& material);
	void capture_mesh_preview(const MeshRef& mesh);

	void update(float dt);

	SceneStats& gather_scene_stats();

private:
	void initialize_default_scene_objects();
	void initialize_preview_scene_objects();

	// Recursively instantiate meshes inside model's node tree
	void instantiate_model_mesh(const MaterialRef& material, SceneObject* model_root, const ModelNode* model_node, const glm::mat4& accumulated_transform);
	
	std::string get_unique_object_name(const std::string& name) const;
	void register_object(SceneObject* object);
	void unregister_object(SceneObject* object);

	void gather_rendering_data() const;
	
	GLuint render_preview_thumbnail() const;
	void frame_camera_on_meshes() const;
	void finish_preview_capture(uint32_t source_id, SceneObject* preview_object);

	void delete_selected_object();
	
	Camera* m_current_editor_camera = nullptr;
	Camera* m_selected_game_camera = nullptr;
	
	SceneObject* m_selected_scene_object = nullptr;

	std::unique_ptr<SceneObject> m_editor_root;
	std::unique_ptr<SceneObject> m_root;
	std::map<SceneObjectType, std::vector<SceneObject*>> m_scene_objects_indexed; // <object name, scene object ptr>

	std::vector<Camera*> m_cameras;
	std::vector<RenderableObject*> m_debug_geometry;
	std::vector<Light*> m_lights;
	std::vector<Mesh*> m_meshes;
	std::vector<ParticleSystem*> m_particle_systems;
	std::vector<AdvancedParticleSystem*> m_advanced_particle_systems;

	SceneStats m_scene_stats = SceneStats();
};
