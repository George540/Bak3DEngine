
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

#include "details.h"

#include <imgui_internal.h>
#include <ranges>

#include "imgui_b3d_extensions.h"

#include "Asset/asset_manager.h"
#include "Asset/asset_uploader.h"
#include "Asset/file_loader.h"

#include "Renderer/renderer_resources.h"
#include "Renderer/Resources/mesh_data.h"
#include "Renderer/Resources/texture.h"

#include "Scene/scene.h"
#include "Scene/scene_definitions.h"
#include "Scene/scene_manager.h"
#include "Scene/Objects/Particle/particle_system.h"

using namespace std;

namespace
{
    constexpr ImVec2 IMAGE_BUTTON_PROPERTY_SIZE = ImVec2(50.0f, 50.0f);
    constexpr ImVec2 POPUP_SIZE = ImVec2(200, 300);

    vector<string> m_light_type_items = { };

    char selected_object_name_buffer[64] = "";

    // Vec4 uniforms whose channels each mean something different get split into separate labelled properties.
    // Fill in for different exceptions.
    const unordered_map<string, array<const char*, 4>> CHANNEL_LABELS =
    {
        { "material.surface_parameters", { "Ambient", "Diffuse", "Specular", "Shininess" } }
    };

    void set_active_status_for_object_hierarchy(const SceneObject* selected_object)
    {
        for (const auto& child : selected_object->children)
        {
            child->is_active = selected_object->is_active;
            set_active_status_for_object_hierarchy(child.get());
        }
    }

    // Generic picker button for any ResourceMap<T>. Returns true when the selection changed.
    template<typename T>
    bool draw_property_button_selection_item(string* selected_name, const char* label, const char* tooltip_desc,
                                             const ResourceMap<T>& resource_map, const char* popup_title,
                                             const function<bool(const Asset*)>& filter = nullptr,
                                             const bool allow_none = false)
    {
        const string popup_id = string("##picker_") + label;
        const string before_pick = *selected_name;

        const bool has_selection = !selected_name->empty() && resource_map.contains(*selected_name);

        bool open_requested;
        if (has_selection)
        {
            const ImTextureID preview_id = ImGuiB3D::GetAssetPreviewTextureId(resource_map.get(*selected_name).ref()->resource);
            open_requested = ImGuiB3D::PropertyImageButton(label, tooltip_desc, preview_id, IMAGE_BUTTON_PROPERTY_SIZE, ImVec2(0, 1), ImVec2(1, 0));
        }
        else
        {
            open_requested = ImGuiB3D::PropertyButton(label, "None", tooltip_desc, IMAGE_BUTTON_PROPERTY_SIZE);
        }

        if (open_requested)
        {
            const ImVec2 mouse_pos = ImGui::GetMousePos();
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            const ImVec2 work_pos  = viewport->WorkPos;
            const ImVec2 work_size = viewport->WorkSize;

            ImVec2 final_pos = mouse_pos;
            if (final_pos.x + POPUP_SIZE.x > work_pos.x + work_size.x)
            {
                final_pos.x = work_pos.x + work_size.x - POPUP_SIZE.x;
            }
            if (final_pos.y + POPUP_SIZE.y > work_pos.y + work_size.y)
            {
                final_pos.y = work_pos.y + work_size.y - POPUP_SIZE.y;
            }
            final_pos.x = ImMax(final_pos.x, work_pos.x);
            final_pos.y = ImMax(final_pos.y, work_pos.y);

            ImGui::SetNextWindowPos(final_pos);
            ImGui::OpenPopup(popup_id.c_str());
        }

        ImGuiB3D::AssetPickerPopup(popup_id.c_str(), popup_title, resource_map, selected_name, filter, 50.0f, allow_none);

        ImGui::SameLine();

        ImGui::Text("%s", selected_name->empty() ? "None" : selected_name->c_str());

        return *selected_name != before_pick;
    }

    // Convert to readable display: For example, "material.use_diffuse_texture" to "Use Diffuse Texture"
    string make_label(const string& name)
    {
        string label = name.substr(name.find_last_of('.') + 1); // npos + 1 == 0
        bool new_word = true;
        for (char& c : label)
        {
            if (c == '_') { c = ' '; new_word = true; }
            else { if (new_word) c = static_cast<char>(toupper(static_cast<unsigned char>(c))); new_word = false; }
        }
        return label;
    }

    bool draw_material_property(MaterialAssetRef& material, const MaterialProperty& property)
    {
        const string label = make_label(property.name);
        const char* property_label = label.c_str();
        const string& n = property.name;

        switch (const MaterialPropertyDisplayType display = property.display_type)
        {
            case MaterialPropertyDisplayType::Default: break;
            case MaterialPropertyDisplayType::Bool:
            {
                bool v = material->get_bool(n);
                if (ImGuiB3D::PropertyToggle(property_label, &v))
                {
                    material->set_bool(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Float:
            {
                float v = material->get_float(n);
                if (ImGuiB3D::PropertyDragFloat(property_label, &v, 0.01f))
                {
                    material->set_float(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Vec3:
            case MaterialPropertyDisplayType::Transform3:
            {
                glm::vec3 v = material->get_vec3(n);
                if (ImGuiB3D::PropertyDragFloat3(property_label, &v, 0.01f, 0.0f, 0.0f, "%.3f", nullptr, display == MaterialPropertyDisplayType::Transform3))
                {
                    material->set_vec3(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Color3:
            {
                glm::vec3 v = material->get_vec3(n);
                if (ImGuiB3D::ColorPicker3(property_label, &v))
                {
                    material->set_vec3(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Color4:
            {
                glm::vec4 v = material->get_vec4(n);
                if (ImGuiB3D::ColorPicker4(property_label, &v))
                {
                    material->set_vec4(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Channels:
            {
                glm::vec4 v = material->get_vec4(n);
                const auto& labels = CHANNEL_LABELS.at(n);
                bool changed = false;
                for (int i = 0; i < 4; ++i)
                {
                    changed |= ImGuiB3D::PropertyDragFloat(labels[i], &v[i], i == 3 ? 0.5f : 0.01f, 0.0f, FLT_MAX);
                }
                if (changed)
                {
                    material->set_vec4(n, v);
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Texture:
            {
                string texture_name = material->has_texture_of_type(property.texture_slot) ? material->get_texture_by_type(property.texture_slot) : "";
                if (draw_property_button_selection_item(&texture_name, property_label, nullptr, AssetManager::Textures, "Texture Selection", nullptr, true))
                {
                    if (texture_name.empty())
                    {
                        material->remove_texture_by_type(property.texture_slot);
                    }
                    else
                    {
                        material->set_texture_by_type(property.texture_slot, texture_name);
                    }
                    return true;
                }
                break;
            }
            case MaterialPropertyDisplayType::Cubemap:
            {
                string key = material->has_texture_of_type(property.texture_slot) ? FileLoader::get_name_from_filename(material->get_texture_by_type(property.texture_slot)) : "";
                if (draw_property_button_selection_item(&key, property_label, nullptr, AssetManager::Cubemaps, "Cubemap Selection"))
                {
                    material->set_texture_by_type(property.texture_slot, key);
                    return true;
                }
                break;
            }
        default:
            break;
        }
        return false;
    }
}

Details::Details() : EditorPanel("Details")
{
    // Could be hardcoded since we know the light types already, but let's keep it modular.
    constexpr int light_types_num = static_cast<int>(LightType::Max);
    m_light_type_items.reserve(light_types_num);
    for (int light_type_id = 0; light_type_id < light_types_num; light_type_id++)
    {
        const LightType light_type = static_cast<LightType>(light_type_id);
        string label = light_type_to_string(light_type);
        m_light_type_items.push_back(label);
    }
}

void Details::begin_frame()
{
    EditorPanel::begin_frame();
}

void Details::update()
{
    EditorPanel::update();

    draw_object();
}

void Details::end_frame()
{
    EditorPanel::end_frame();
}

void Details::draw_object()
{
    if (SceneObject* selected_object = SceneManager::get_current_scene()->get_selected_scene_object())
    {
        draw_scene_object_section(selected_object);

        if (selected_object->get_object_type() == SceneObjectType::Camera)
        {
            ImGuiB3D::SeparatorWithSpacing();
            draw_camera_section(dynamic_cast<Camera*>(selected_object));
        }

        if (const auto selected_renderable = dynamic_cast<RenderableObject*>(selected_object))
        {
            ImGuiB3D::SeparatorWithSpacing();

            draw_renderable_object_section(selected_renderable);
            if (selected_renderable->get_object_type() == SceneObjectType::Mesh && selected_renderable->has_material())
            {
                ImGuiB3D::SeparatorWithSpacing();
                const string material_key = RenderResources::Materials.find_name(selected_renderable->get_material().operator->());
                if (AssetManager::Materials.contains(material_key))
                {
                    draw_material_section(material_key);
                }
            }

            if (selected_renderable->get_object_type() == SceneObjectType::Light)
            {
                ImGuiB3D::SeparatorWithSpacing();

                draw_light_section(dynamic_cast<Light*>(selected_renderable));
            }
            else if (selected_renderable->get_object_type() == SceneObjectType::ParticleSystem)
            {
                ImGuiB3D::SeparatorWithSpacing();

                draw_particle_system_section(dynamic_cast<ParticleSystem*>(selected_renderable));
            }
        }

        ImGui::EndDisabled();
    }
    else
    {
        ImGui::TextDisabled("No object currently selected to inspect. Select from the Scene Graph to view details.");
    }
}

void Details::draw_scene_object_section(SceneObject* selected_object)
{
    if (ImGui::Checkbox("##active", &selected_object->is_active))
    {
        set_active_status_for_object_hierarchy(selected_object);
    }

    ImGui::SameLine();
    
    ImGui::PushID(selected_object);

    // Safely sync the buffer with the object name when there is no active input
    if (!ImGui::IsItemActive())
    {
        strncpy_s(selected_object_name_buffer, selected_object->get_object_name().c_str(), sizeof(selected_object_name_buffer) - 1);
        selected_object_name_buffer[sizeof(selected_object_name_buffer) - 1] = '\0';
    }
    
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputText("##object_name", selected_object_name_buffer, IM_ARRAYSIZE(selected_object_name_buffer), ImGuiInputTextFlags_EnterReturnsTrue))
    {
        selected_object->set_object_name(string(selected_object_name_buffer));
    }

    ImGui::PopID();

    ImGuiB3D::SeparatorWithSpacing();

    ImGui::BeginDisabled(!selected_object->is_active);
    
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Transform"))
    {
        // Position
        glm::vec3 position = selected_object->transform.get_local_position();
        if (ImGuiB3D::PropertyDragFloat3("Position", &position, 0.1f, 0.0f, 0.0f, "%.3f", "Translate scene object.", true, B3D_DEFAULT_TRANSFORM_LABEL_HORIZONTAL_WIDTH_RATIO))
        {
            selected_object->transform.set_local_position(position);
        }
        ImGui::SameLine();
        if (ImGuiB3D::ColoredButton("Reset##Position"))
        {
            selected_object->transform.set_local_position(glm::vec3(0.0f));
        }

        // Euler Rotation
        glm::vec3 rotation = selected_object->transform.get_local_euler_rotation();
        if (ImGuiB3D::PropertyDragFloat3("Rotation", &rotation, 0.1f, 0.0f, 0.0f, "%.3f", "Rotate scene object based on Euler angles.", true, B3D_DEFAULT_TRANSFORM_LABEL_HORIZONTAL_WIDTH_RATIO))
        {
            selected_object->transform.set_local_euler_rotation(rotation);
        }
        ImGui::SameLine();
        if (ImGuiB3D::ColoredButton("Reset##Rotation"))
        {
            selected_object->transform.set_local_euler_rotation(glm::vec3(0.0f));
        }

        // Scale
        glm::vec3 scale = selected_object->transform.get_local_scale();
        if (ImGuiB3D::PropertyDragFloat3("Scale", &scale, 0.1f, 0.0f, 0.0f, "%.3f", "Scale scene object.", true, B3D_DEFAULT_TRANSFORM_LABEL_HORIZONTAL_WIDTH_RATIO))
        {
            selected_object->transform.set_local_scale(scale);
        }
        ImGui::SameLine();
        if (ImGuiB3D::ColoredButton("Reset##Scale"))
        {
            selected_object->transform.set_local_scale(glm::vec3(1.0f));
        }

        ImGui::TreePop();
    }
}

void Details::draw_renderable_object_section(RenderableObject* selected_renderable)
{
    // @TODO: Make material data editable through separate panel
    if (selected_renderable->get_object_type() != SceneObjectType::Mesh)
    {
        return;
    }
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Renderable Data"))
    {
        bool is_visible = selected_renderable->is_visible();
        ImGuiB3D::PropertyToggle("Visible", &is_visible, "Whether object gets drawn every frame.");
        selected_renderable->set_visible(is_visible);

        if (selected_renderable->get_object_type() == SceneObjectType::Mesh)
        {
            // Material
            string material_name = selected_renderable->has_material() ? RenderResources::Materials.find_name(selected_renderable->get_material().operator->()) : "";
            if (draw_property_button_selection_item(&material_name, "Material", "Select the material used to render this object.", AssetManager::Materials, "Material Selection")
                && RenderResources::Materials.contains(material_name))
            {
                selected_renderable->set_material(RenderResources::get_material(material_name));
            }

            // Mesh (MeshData only; hides Grid/Quad layouts)
            string mesh_name = selected_renderable->has_mesh() ? RenderResources::Meshes.find_name(selected_renderable->get_mesh().operator->()) : "";
            if (draw_property_button_selection_item(&mesh_name, "Mesh", "Select the mesh geometry of this object.", AssetManager::Meshes, "Mesh Selection")
                && RenderResources::Meshes.contains(mesh_name))
            {
                selected_renderable->set_mesh(RenderResources::get_mesh(mesh_name));
            }
        }
        else
        {
            if (selected_renderable->get_material())
            {
                ImGui::Text("Material: %s", selected_renderable->get_material()->get_object_name().c_str());
            }
            if (selected_renderable->get_mesh())
            {
                ImGui::Text("Mesh: %s", selected_renderable->get_mesh()->get_object_name().c_str());
            }
        }

        ImGui::TreePop();
    }
}

void Details::draw_camera_section(Camera* camera)
{
    if (!camera)
    {
        return;
    }

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Camera"))
    {
        float fov = camera->get_fov();
        if (ImGuiB3D::PropertySliderFloat("Field of View", &fov, Camera::MIN_FOV, Camera::MAX_FOV, "%.1f", "Vertical field of view in degrees."))
            camera->set_fov(fov);

        float near_plane = camera->get_near_plane();
        if (ImGuiB3D::PropertySliderFloat("Near Plane", &near_plane, 0.01f, 10.0f, "%.2f", "Near clipping distance."))
            camera->set_near_plane(near_plane);

        float far_plane = camera->get_far_plane();
        if (ImGuiB3D::PropertySliderFloat("Far Plane", &far_plane, camera->get_near_plane() + 0.01f, 1000.0f, "%.1f", "Far clipping distance."))
            camera->set_far_plane(far_plane);

        float aspect = camera->get_aspect_ratio();
        if (ImGuiB3D::PropertySliderFloat("Aspect Ratio", &aspect, 0.5f, 3.0f, "%.2f", "Width / height of the game camera's output."))
            camera->set_aspect_ratio(aspect);

        ImGui::TreePop();
    }
}

void Details::draw_light_section(Light* light)
{
    if (!light)
    {
        return;
    }

    // Light Type
    const LightType light_type = light->get_type();
    if (ImGuiB3D::PropertyBeginDropdown("Type", light_type_to_string(light_type), "Select Light Caster type. Choices are:\n"
                                                                                                                  " - Directional\n"
                                                                                                                  " - Point\n"
                                                                                                                  " - Spot\n"
                                                                                                                  " - Area"))
    {
        for (int light_type_index = 0; light_type_index < m_light_type_items.size(); light_type_index++)
        {
            ImGui::PushID(light_type_index);

            const bool is_selected = (light_type_to_string(light_type) == m_light_type_items[light_type_index].c_str());

            if (ImGui::Selectable(m_light_type_items[light_type_index].c_str(), is_selected))
            {
                light->set_type(static_cast<LightType>(light_type_index));
            }

            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }

            ImGui::PopID();
        }

        ImGui::EndCombo();
    }

    bool cast_shadows = light->get_cast_shadows();
    if (ImGuiB3D::PropertyToggle("Cast Shadows", &cast_shadows, "Whether to cast shadows in the scene"))
    {
        light->set_cast_shadows(cast_shadows);
    }

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Coloration"))
    {
        // Intensity
        float intensity = light->get_intensity();
        if (ImGuiB3D::PropertyDragFloat("Intensity", &intensity, 0.1f, 0.001f, 0.0f, "%.3f", "Intensity of the light"))
        {
            light->set_intensity(intensity);
        }

        // Color
        glm::vec3 light_color = light->get_diffuse();
        if (ImGuiB3D::ColorPicker3("Color", &light_color, "Change light's color"))
        {
            light->set_diffuse(light_color);
        }

        ImGui::TreePop();
    }

    // Unique light type properties
    if (light_type == LightType::Point || light_type == LightType::Spot)
    {
        const string light_type_string = light_type_to_string(light_type);
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode(light_type_string.c_str()))
        {
            // Attenuation Radius
            float attenuation = light->get_attenuation_radius();
            if (ImGuiB3D::PropertySliderFloat("Attenuation Radius", &attenuation, 0.0f, 300.0f, "%.1f", "Alter attenuation radius of the light. Controls linear and quadratic factors of attenuation calculation."))
            {
                light->set_attenuation(attenuation);
            }

            if (light_type == LightType::Spot)
            {
                // Cone size
                float cone_size = light->get_cone_size();
                if (ImGuiB3D::PropertySliderFloat("Cone Size", &cone_size, 1.0f, 180.0f, "%.1f", "Alter cone angle of the spotlight. The greater the size, the greater the light casting area."))
                {
                    light->set_cone_size(cone_size);
                }

                // Inner Cone Angle
                bool cone_angles_changed = false;
                float inner = light->get_cone_angle_inner_cutoff();
                float outer = light->get_cone_angle_outer_cutoff();
                cone_angles_changed |= ImGuiB3D::PropertySliderFloat("Inner Cone Angle", &inner, 1.0f, 170.0f, "%.1f", "Alter inner cone angle cutoff of the spotlight. The larger the value, the smoother the cutoff.");
                cone_angles_changed |= ImGuiB3D::PropertySliderFloat("Outer Cone Angle", &outer, inner, 180.0f, "%.1f", "Alter outer cone angle cutoff of the spotlight. The larger the value, the smoother the cutoff.");
                if (cone_angles_changed)
                {
                    light->set_cone_angles(inner, outer);
                }
            }

            ImGui::TreePop();
        }
    }
}

void Details::draw_model_section()
{
    /*ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Model Data"))
    {
        ImGuiB3D::PropertyDropdown("Model", m_model_name_items, &model_selection_index, "Select one of the loaded resource models to render in the scene.");
        const string selected_model_name = m_model_name_items[model_selection_index];
        Model* selected_model = model_selection_index > 0 ? ResourceManager::get_model(selected_model_name).ref()->resource : nullptr;
        //m_current_model = Scene::instance->get_model();

        bool is_model_different = selected_model && m_current_model ? selected_model->get_object_name() != m_current_model->get_object_name() : selected_model != m_current_model;
        if (is_model_different)
        {
            m_current_model = selected_model;
            //Scene::instance->set_model(m_current_model);
        }

        if (m_current_model)
        {
            ImGui::Text("Vertices:  %zu", m_current_model->get_vertices());
            ImGui::Text("Edges:     %zu", m_current_model->get_unique_edges());
            ImGui::Text("Faces:     %zu", m_current_model->get_faces());
        }

        ImGui::TreePop();
    }

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Material Data"))
    {
        if (m_current_model)
        {
            const MaterialRef model_material = m_current_model->get_current_material();

            glm::vec4 surface_parameters = model_material->get_vec4("material.surface_parameters");

            draw_texture_property_section(model_material, "diffuse", aiTextureType_DIFFUSE, "material.surface_parameters.y", surface_parameters.y);
            draw_texture_property_section(model_material, "specular", aiTextureType_SPECULAR, "material.surface_parameters.z", surface_parameters.z);
            draw_texture_property_section(model_material, "normal", aiTextureType_NORMALS, "", surface_parameters.z);

            // Gamma Correction
            bool gamma_correction = model_material->get_bool("material.use_gamma_correction");
            ImGuiB3D::PropertyToggle("Gamma Correction", &gamma_correction, "Toggle between linear and gamma space for texture brightness.");
            model_material->set_bool("material.use_gamma_correction", gamma_correction);

            // Shininess
            ImGuiB3D::PropertySliderFloat("Shininess", &surface_parameters.w, 0.0f, 1.0f, "%.3f", "Control the shininess of the material.");

            // Ambient
            ImGuiB3D::PropertySliderFloat("Ambient", &surface_parameters.x, 0.0f, 1.0f, "%.3f");

            model_material->set_vec4("material.surface_parameters", surface_parameters);

            ImGuiB3D::MultiSpacing(3);

            // Apply Button
            if (ImGuiB3D::PropertyButton("Apply", "Save Changes", "Save material data if changed to corresponding material JSON file."))
            {
                model_material->save_to_file();
            }
        }

        ImGui::TreePop();
    }*/
}

void Details::draw_particle_system_section(ParticleSystem* particle_system)
{
    const int emitters_num = particle_system->get_emitters().size();
    ImGui::Text("Emitters (%d)", emitters_num);

    ImGui::SameLine();

    if (ImGuiB3D::ColoredButton("+", ImVec2(40, 0), B3D_COLOR_GREEN))
    {
        particle_system->add_emitter();
    }

    ImGui::SameLine();

    if (ImGuiB3D::ColoredButton("-", ImVec2(40, 0), B3D_COLOR_RED))
    {
        particle_system->remove_last_emitter();
    }

    for (auto& emitter : particle_system->get_emitters())
    {
        const string emitter_sub_label = emitter.get()->get_name();
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNodeEx(emitter_sub_label.c_str(), ImGuiTreeNodeFlags_Framed))
        {
            draw_particle_emitter_section(*emitter);

            ImGui::TreePop();
        }

        ImGuiB3D::SeparatorWithSpacing();
    }
}

void Details::draw_particle_emitter_section(ParticleEmitter& emitter)
{
    auto& emitter_config = emitter.get_config();

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNodeEx("Metrics", ImGuiTreeNodeFlags_Framed))
    {
        ImGui::Text("Max Particles: %d", emitter.get_max_particles());
        ImGui::Text("Alive Particles: %d", emitter.get_alive_count());
        ImGui::Text("Dead Particles: %d", (emitter.get_max_particles() - emitter.get_alive_count()));
        ImGuiB3D::PropertyToggle("Bounds", &emitter_config.bounds_enabled, "Toggle bounds updating and drawing for debugging.");
        
        ImGui::TreePop();
    }

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNodeEx("Properties", ImGuiTreeNodeFlags_Framed))
    {
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Emission"))
        {
            // Max Particles
            ImGuiB3D::PropertyDragInt("Max Particles", &emitter_config.max_particles, 1, 0, 10000000, "%d", "Control the maximum number of particles that can exist in the scene at once.\n"
                                                                                                                    "The maximum will be reached once emission rate matches the particle's lifetime.");
            // Emission Rate
            ImGuiB3D::PropertyDragFloat("Emission Rate", &emitter_config.emission_rate, 0.1f, 0.0f, static_cast<float>(emitter_config.max_particles), "%.2f", "Control the emission rate of the particle emitter.\n"
                                                                                                                    "Emission is calculated in particles per second (PPS).");
            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Lifetime"))
        {
            // Lifetime
            ImGuiB3D::PropertyDragFloat("Lifetime", &emitter_config.lifetime, 0.01f, 0.01f, 10.0f, "%.2f", "Control the particle's lifetime in seconds.");

            // Randomize Lifetime?
            ImGuiB3D::PropertyToggle("Randomize Lifetime", &emitter_config.randomize_lifetime, "Will particle lifetime be constant or randomized per particle?\n"
                                                                                                               "Control lifetime random offset below for more control.");
            // Lifetime Random Offset
            ImGui::BeginDisabled(!emitter_config.randomize_lifetime);
            ImGuiB3D::PropertyDragFloat("Lifetime Random Offset", &emitter_config.lifetime_rand_offset, 0.01f, 0.0f, emitter_config.lifetime, "%.2f", "Control the particle's lifetime random offset when activated.");
            ImGui::EndDisabled();

            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Velocity"))
        {
            // Velocity
            ImGuiB3D::PropertyDragFloat3("Velocity", &emitter_config.velocity, 0.01f, 0.0f, 10.0f, "%.2f", "Control the particle's velocity in all directions.");

            // Randomize Velocity? Simulate explosions
            ImGuiB3D::PropertyToggle("Randomize Velocity", &emitter_config.randomize_velocity, "Will particle velocity be constant or randomized?\n"
                                                                                                               "Control velocity random offset below for more control.");
            // Velocity Random Offset
            ImGui::BeginDisabled(!emitter_config.randomize_velocity);
            ImGuiB3D::PropertyDragFloat3("Velocity Random Offset", &emitter_config.velocity_rand_offset, 0.01f, 0.0f, 10.0f, "%.2f", "Control the particle's velocity random offset when activated.");
            ImGui::EndDisabled();

            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Scale"))
        {
            // Scale
            ImGuiB3D::PropertyDragFloat("Scale", &emitter_config.scale, 0.01f, 0.01f, 10.0f, "%.2f", "Control the particle's scale.");

            // Randomize Scale?
            ImGuiB3D::PropertyToggle("Randomize Scale", &emitter_config.randomize_scale, "Will particle scale be constant or randomized?\n"
                                                                                                               "Control scale random offset below for more control.");
            // Scale Random Offset
            ImGui::BeginDisabled(!emitter_config.randomize_scale);
            ImGuiB3D::PropertyDragFloat("Scale Random Offset", &emitter_config.scale_rand_offset, 0.01f, 0.01f, emitter_config.scale, "%.2f", "Control the particle's scale random offset when activated.");
            ImGui::EndDisabled();

            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Rotation"))
        {
            // Randomize Rotation?
            ImGuiB3D::PropertyToggle("Randomize Rotation", &emitter_config.randomize_rotation, "Will particle rotation be constant or randomized?\n"
                                                                                                               "Rotation is randomized between 0 and 360 euler angle degrees.");

            // Rotation
            ImGui::BeginDisabled(emitter_config.randomize_rotation);
            ImGuiB3D::PropertyDragFloat("Rotation", &emitter_config.rotation, 0.01f, 0.0f, 360.0f, "%.2f", "Control the particle's rotation.");
            ImGui::EndDisabled();

            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Color"))
        {
            // Randomize Color?
            ImGuiB3D::PropertyToggle("Randomize Color", &emitter_config.randomize_color, "Will particle color be constant or randomized?\n"
                                                                                                               "Control scale random offset below for more control.");
            // Color
            ImGui::BeginDisabled(emitter_config.randomize_color);
            ImGuiB3D::ColorPicker4("Color", &emitter_config.color, "Control particle color in normalized RGBA channel.");
            ImGui::EndDisabled();

            // Sprite
            string selected_sprite_name = emitter.get_texture().is_valid() ? emitter.get_texture()->get_object_name() : "particle_default.png"; // GPU Texture2D has no file name
            
            draw_property_button_selection_item(&selected_sprite_name, "Sprite", "Select particle sprite for current emitter.", AssetManager::Textures, "Sprite Selection");
            
            emitter.set_texture(RenderResources::get_texture(selected_sprite_name));

            ImGui::TreePop();
        }

        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("Behaviour"))
        {
            // Fade with lifetime?
            ImGuiB3D::PropertyToggle("Fade with Lifetime", &emitter_config.fade_with_lifetime, "Will particle fade with lifetime?\nIf yes, particle will be discarded once opacity reaches zero.");

            // Spawn Range within bounding volume
            ImGuiB3D::PropertyDragFloat("Spawn Range", &emitter_config.spawn_range, 0.01f, 0.0f, 10.0f, "%.2f", "Control the spawning range within the particle system's bounding volume.");

            ImGui::TreePop();
        }

        ImGui::TreePop();
    }
}

void Details::draw_material_section(const string& material_key)
{
    string key = material_key;
    MaterialAssetRef material = AssetManager::Materials.get(key);
    if (!material.is_valid())
    {
        return;
    }

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode("Material Properties"))
    {
        ImGui::PushID(material.operator->());
        ImGui::BeginDisabled(material->is_default());

        string name = key;
        if (ImGuiB3D::PropertyInputField("Name", &name, "Material file name. Press Enter to rename the file on disk.") && name != key)
        {
            if (AssetUploader::rename_material(key, name)) { key = name; }   // renames file + asset map + GPU map
        }

        ImGuiB3D::SeparatorWithSpacing(1);

        bool changed = false;
        for (const MaterialProperty& property : material->get_properties())
        {
            if (property.is_hidden)
            {
                continue;
            }
            ImGui::PushID(property.name.c_str());

            changed |= draw_material_property(material, property);

            ImGui::PopID();
        }
        if (changed)
        {
            AssetUploader::upload_material(key);
        }

        ImGuiB3D::SeparatorWithSpacing();
        if (ImGuiB3D::PropertyButton("Save", "Save to File", "Overwrite the material's JSON file on disk with the current values."))
        {
            material->save_to_file();
        }

        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::TreePop();
    }
}
