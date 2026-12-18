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

#include <glm/detail/type_quat.hpp>

#include "Scene/scene_definitions.h"
#include "Scene/scene_object.h"

#include "Core/core_interface.h"

#include "Renderer/renderer_descriptors.h"

#include "Renderer/renderer_resource.h"
#include "Renderer/Buffers/buffer.h"
#include "Renderer/Buffers/vertex_array.h"
#include "Renderer/Resources/material.h"

/*
 * Base primitive object class for drawable engine scene objects.
 * Contains data for initializing, binding, drawing and cleaning up.
 */
class RenderableObject : public SceneObject, public IRenderable
{
protected:
    // A Renderable Object (RO) currently has only one mesh at a time.
    // An Instanced Renderable Object (IRO) will be able to have multiple instances of the same mesh reference.
    MeshSlot m_mesh_slot;
    MaterialSlot m_material_slot;

    bool m_is_visible = true;

    void apply_material() const { if (has_material()) (*m_material_slot)->apply(); }
public:
    RenderableObject(const MaterialRef& material, const glm::vec3 position, const std::string& name, const bool is_editor_only = false);
    ~RenderableObject() override = default;

    void update(float dt) override;
    void draw() const override;

    void set_mesh(const MeshRef& mesh) const { *m_mesh_slot = mesh; }
    void set_mesh_slot(const MeshSlot& mesh_slot) { m_mesh_slot = mesh_slot; }
    bool has_mesh() const { return m_mesh_slot && *m_mesh_slot && m_mesh_slot->is_valid(); }
    MeshRef get_mesh() const { return *m_mesh_slot; }

    void set_material(const MaterialRef& material) const { *m_material_slot = material; } // Standalone objects swap their own slot
    void set_material_slot(const MaterialSlot& slot) { m_material_slot = slot; } // Adopt a shared slot from a parent model
    bool has_material() const { return m_material_slot && *m_material_slot && m_material_slot->is_valid(); }
    MaterialRef get_material() const { return *m_material_slot; }

    void set_visible(bool visible) { m_is_visible = visible; }
    bool is_visible() const { return m_is_visible; }
};

/*
 * Instanced version of the object class, containing an instanced buffer.
 * Used for drawing multiple instances of the same object in the same draw call.
 */
class InstancedRenderableObject : public RenderableObject
{
protected:
    std::unique_ptr<InstanceBuffer> m_instance_buffer;
    std::unique_ptr<VertexArray> m_instanced_vao;
    std::vector<InstanceGPUData> m_instances;
    int m_capacity = 0;

    void ensure_capacity();
    void upload_instance_data() const;
public:
    InstancedRenderableObject(const MaterialRef& material, const glm::vec3 position, const std::string& name);
    ~InstancedRenderableObject() override;

    void draw() const override;

    int add_instance(const glm::vec3& position, const glm::quat& rotation = glm::quat(1, 0, 0, 0), float scale = 1.0f, const glm::vec4& color = glm::vec4(1, 0, 0, 0));
    void remove_instance(int index);
    void set_instance_data(int index, const glm::vec3& position, const glm::quat& rotation, float scale, const glm::vec4& color);

    std::vector<InstanceGPUData> get_instances() const { return m_instances; }
    int  get_instance_count() const { return static_cast<int>(m_instances.size()); }
};
