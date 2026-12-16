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

#include "asset_viewer.h"

#include <algorithm>
#include <ranges>
#include <utility>

#include "imgui_b3d_extensions.h"
#include "Asset/model.h"
#include "Asset/resource_manager.h"
#include "Asset/texture.h"
#include "Scene/scene_manager.h"

using namespace std;

namespace
{
    string m_search_name_string;
    string m_selected_texture;

    // Panel Settings
    constexpr float DEFAULT_TILE_SIZE = 90.0f;
    constexpr float DEFAULT_TILE_INNER_PADDING = 6.0f;
    constexpr float DEFAULT_TILE_CELL_PADDING = 3.0f;
    constexpr bool DEFAULT_AUTO_HIDE_LABELS = true;

    float m_tile_size = DEFAULT_TILE_SIZE;
    float m_tile_inner_padding = DEFAULT_TILE_INNER_PADDING;
    float m_tile_cell_padding = DEFAULT_TILE_CELL_PADDING;
    bool m_auto_hide_labels = DEFAULT_AUTO_HIDE_LABELS;
    bool m_show_labels = true;
    bool m_show_tooltips = true;

    constexpr float TILE_LABEL_GAP = 4.0f; // image to label
    constexpr float AUTO_HIDE_LABELS_THRESHOLD = 50.0f;

    bool tile_settings_modified()
    {
        return m_tile_size != DEFAULT_TILE_SIZE
            || m_tile_inner_padding != DEFAULT_TILE_INNER_PADDING
            || m_tile_cell_padding != DEFAULT_TILE_CELL_PADDING
            || m_auto_hide_labels != DEFAULT_AUTO_HIDE_LABELS;
    }

    void reset_tile_settings()
    {
        m_tile_size = DEFAULT_TILE_SIZE;
        m_tile_inner_padding = DEFAULT_TILE_INNER_PADDING;
        m_tile_cell_padding = DEFAULT_TILE_CELL_PADDING;
        m_auto_hide_labels = DEFAULT_AUTO_HIDE_LABELS;
    }

    bool labels_visible()
    {
        if (!m_show_labels)
        {
            return false;
        }
        return !m_auto_hide_labels || m_tile_size >= AUTO_HIDE_LABELS_THRESHOLD;
    }

    float tile_width()
    {
        return m_tile_size + m_tile_inner_padding * 2.0f;
    }

    float tile_height()
    {
        float height = m_tile_size + m_tile_inner_padding * 2.0f;
        if (labels_visible())
        {
            height += TILE_LABEL_GAP + ImGui::GetTextLineHeight();
        }
        return height;
    }

    // Button background + image + truncated label drawn inside the button's rect
    bool draw_tile_button(const string& id, const ImTextureID texture_id, const string& label)
    {
        const ImVec2 size(tile_width(), tile_height());
        const bool clicked = ImGuiB3D::ColoredButton(id.c_str(), size);

        const ImVec2 rect_min = ImGui::GetItemRectMin();
        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        const ImVec2 image_min(rect_min.x + m_tile_inner_padding, rect_min.y + m_tile_inner_padding);
        const ImVec2 image_max(image_min.x + m_tile_size, image_min.y + m_tile_size);
        draw_list->AddImage(texture_id, image_min, image_max, ImVec2(0, 1), ImVec2(1, 0));

        if (labels_visible())
        {
            const string text = ImGuiB3D::TruncateLabel(label, m_tile_size);
            const float text_width = ImGui::CalcTextSize(text.c_str()).x;
            const ImVec2 text_pos(rect_min.x + (size.x - text_width) * 0.5f, image_max.y + TILE_LABEL_GAP);
            draw_list->AddText(text_pos, ImGui::GetColorU32(ImGuiCol_Text), text.c_str());
        }

        return clicked;
    }
}

AssetPanel::AssetPanel() : EditorPanel("Assets")
{
    
}

void AssetPanel::begin_frame()
{
    EditorPanel::begin_frame();
}

void AssetPanel::update()
{
    build_asset_tree();

    EditorPanel::update();

    ImGuiB3D::SeparatorWithSpacing(1);

    draw_folder_tree();

    ImGui::SameLine();

    ImGui::BeginChild("##assets_panel", ImVec2(0, 0), true);
    draw_asset_grid(m_selected_folder ? *m_selected_folder : m_root);
    ImGui::EndChild();
}

void AssetPanel::end_frame()
{
    EditorPanel::end_frame();
}

void AssetPanel::draw_toolbar()
{
    draw_tile_settings_popup();

    ImGui::SameLine();

    if (ImGuiB3D::ColoredButton("Clear"))
    {
        m_search_name_string = "";
    }

    ImGui::SameLine();
    
    static char search_buffer[64] = "";
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputTextWithHint("##asset_filter", "Filter assets by name...", search_buffer, IM_ARRAYSIZE(search_buffer)))
    {
        m_search_name_string = string(search_buffer);
    }
}

void AssetPanel::draw_tile_settings_popup()
{
    if (ImGuiB3D::ColoredButton("Tile Settings"))
    {
        ImGui::OpenPopup("Tile Settings Popup");
    }

    const ImVec2 button_position = ImGui::GetItemRectMin();
    const float button_height = ImGui::GetItemRectSize().y;
    ImGui::SetNextWindowPos(ImVec2(button_position.x, button_position.y + button_height));
    ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f));

    if (ImGui::BeginPopup("Tile Settings Popup", ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove))
    {
        ImGui::SeparatorText("Tile Settings");

        ImGui::BeginDisabled(!tile_settings_modified());
        if (ImGuiB3D::ColoredButton("Reset to Defaults", ImVec2(-FLT_MIN, 0.0f)))
        {
            reset_tile_settings();
        }
        ImGui::EndDisabled();
        ImGuiB3D::ToolTipExtendedText("Restores tile size, cell padding, inner padding and auto-hide labels to their default values.");

        ImGui::Spacing();

        if (ImGui::BeginTable("TileSettingsTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings))
        {
            ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthStretch, 0.45f);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.55f);

            const auto begin_row = [](const char* label, const char* tooltip)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(label);
                ImGuiB3D::ToolTipExtendedText(tooltip);
                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-FLT_MIN);
            };

            begin_row("Tile Size", "Size of the grid tiles in pixels.");
            ImGui::SliderFloat("##tile_size", &m_tile_size, 30.0f, 160.0f, "%.0f px");

            begin_row("Cell Padding", "Gap between neighboring tiles in the grid in pixels.");
            ImGui::SliderFloat("##tile_cell_padding", &m_tile_cell_padding, 0.0f, 16.0f, "%.0f px");

            begin_row("Inner Padding", "Space between a tile's edge and its image and label in pixels.");
            ImGui::SliderFloat("##tile_inner_padding", &m_tile_inner_padding, 0.0f, 16.0f, "%.0f px");

            begin_row("Auto-Hide Labels", "Automatically hides tile labels when the tile size is below 50 pixels, where truncated names are no longer readable.");
            ImGui::Checkbox("##auto_hide_labels", &m_auto_hide_labels);

            ImGui::EndTable();
        }

        ImGui::EndPopup();
    }
}

void AssetPanel::draw_folder_tree()
{
    ImGui::BeginChild("##folder_panel", ImVec2(180, 0), true);
    ImGui::SetNextItemOpen(true, ImGuiCond_Always);
    ImGuiTreeNodeFlags root_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (m_selected_folder == &m_root)
    {
        root_flags |= ImGuiTreeNodeFlags_Selected;
    }

    // Render the root node once using m_root data
    if (ImGui::TreeNodeEx(m_root.full_path.c_str(), root_flags, "%s", m_root.name.c_str()))
    {
        if (ImGui::IsItemClicked())
        {
            m_selected_folder = &m_root;
        }

        // Kick off the recursion for the child nodes
        draw_folder_subtree(m_root);

        ImGui::TreePop();
    }
    ImGui::EndChild();
}

void AssetPanel::draw_folder_subtree(AssetTreeNode& node)
{
    for (auto& child : node.sub_folders | views::values)
    {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (m_selected_folder == child.get())
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        const bool is_tree_open = ImGui::TreeNodeEx(child->full_path.c_str(), flags, "%s", child->name.c_str());
        if (ImGui::IsItemClicked())
        {
            m_selected_folder = child.get();
        }

        if (is_tree_open)
        {
            draw_folder_subtree(*child);
            ImGui::TreePop();
        }
    }
}

void AssetPanel::draw_asset_grid(AssetTreeNode& node)
{
    const float cell_size = tile_width() + m_tile_cell_padding * 2.0f;
    const float available_width = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ScrollbarSize;
    const int columns = max(1, static_cast<int>(available_width / cell_size));

    ImGui::BeginChild("##asset_grid", ImVec2(0, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(m_tile_cell_padding, m_tile_cell_padding));
    if (ImGui::BeginTable("##asset_table", columns, ImGuiTableFlags_SizingFixedFit))
    {
        for (auto& [name, child] : node.sub_folders)
        {
            if (!m_search_name_string.empty() && !ImGuiB3D::StringContainsIgnoreCase(name, m_search_name_string))
            {
                continue;
            }
            ImGui::TableNextColumn();
            draw_folder_tile(child.get());
        }

        for (auto& [name, asset] : node.assets)
        {
            if (!m_search_name_string.empty() && !ImGuiB3D::StringContainsIgnoreCase(name, m_search_name_string))
            {
                continue;
            }
            ImGui::TableNextColumn();
            draw_asset_tile(name, asset);
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();
}

void AssetPanel::draw_folder_tile(AssetTreeNode* folder)
{
    ImGui::PushID(folder);

    const TextureAssetRef folder_icon = !folder->sub_folders.empty() || !folder->assets.empty() ? ResourceManager::get_texture("folder_icon.png") : ResourceManager::get_texture("folder_icon_empty.png");
    const ImTextureID texture_id = folder_icon ? folder_icon->get_texture_id() : 0;

    if (draw_tile_button("##folder_button", texture_id, folder->name))
    {
        m_selected_folder = folder;
    }

    ImGui::PopID();
}

void AssetPanel::draw_asset_tile(const string& name, Asset* asset)
{
    if (!asset)
    {
        return;
    }

    const ImVec2 image_size = { m_tile_size, m_tile_size };

    const auto texture_asset = dynamic_cast<Texture2D*>(asset);
    const GLuint thumbnail_id = asset->get_thumbnail_id();
    ImTextureID texture_id;
    if (texture_asset)
    {
        texture_id = texture_asset->get_texture_id();
    }
    else if (thumbnail_id != 0)
    {
        texture_id = thumbnail_id;
    }
    else
    {
        texture_id = asset->get_object_id();
    }

    ImGui::PushID(name.c_str());

    const bool clicked = draw_tile_button("##asset_button", texture_id, name);

    if (ImGui::IsItemActive() || ImGui::IsItemHovered())
    {
        const ImU32 overlay_color = ImGui::IsItemActive()
            ? IM_COL32(100, 160, 255, 120)
            : IM_COL32(100, 160, 255, 60);
        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), overlay_color, 4.0f);
    }

    if (m_show_tooltips && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
    {
        ImGuiB3D::AssetTooltip(asset);
    }

    if (const auto model_asset = dynamic_cast<Model*>(asset); clicked && model_asset)
    {
        const glm::vec3 spawn_position = SceneManager::get_current_scene()->process_spawn_position();
        SceneObject* object_to_parent = SceneManager::get_current_scene()->get_selected_scene_object();
        SceneManager::get_current_scene()->instantiate_model(ResourceManager::get_model(model_asset->get_file_name()), object_to_parent, spawn_position);
    }

    ImGui::PopID();
}

template <typename T>
void AssetPanel::insert_to_tree(const ResourceMap<T>& map)
{
    for (auto& [name, ref] : map.all())
    {
        Asset* asset = ref.ref()->asset;
        if (!asset)
        {
            continue;
        }

        // Skip texture assets that are meant to be for editor-based entities only.
        // Those are not viewable or usable in the engine.
        if (const auto* texture = dynamic_cast<Texture2D*>(asset); texture && texture->is_editor_texture())
        {
            continue;
        }

        auto base_directory = string(BAK3D_ASSETS_DIR);
        string directory = asset->get_directory();
        if (directory.contains(base_directory))
        {
            directory = directory.substr(base_directory.size());
        }
        
        // Remove trailing slashes, if any
        while (!directory.empty() && (directory.front() == '/' || directory.front() == '\\'))
        {
            directory.erase(directory.begin());
        }

        AssetTreeNode* current = &m_root;
        size_t start = 0;
        while (start < directory.size())
        {
            const size_t slash = directory.find_first_of('/', start);
            if (string segment = directory.substr(start, slash == string::npos ? string::npos : slash - start); !segment.empty())
            {
                auto it = current->sub_folders.find(segment);
                if (it == current->sub_folders.end())
                {
                    auto node = make_unique<AssetTreeNode>();
                    node->name = segment;
                    node->full_path = current->full_path.empty() ? segment : current->full_path + "/" + segment;
                    it = current->sub_folders.emplace(segment, move(node)).first;
                }
                current = it->second.get();
            }

            if (slash == string::npos)
            {
                break;
            }
            start = slash + 1;
        }

        current->assets.emplace_back(name, asset);
    }
}

void AssetPanel::build_asset_tree()
{
    const size_t current_assets_count = ResourceManager::Models.size()
                                        + ResourceManager::Textures.size()
                                        + ResourceManager::Materials.size();
    if (current_assets_count == m_last_asset_count)
    {
        return;
    }

    string previous_path = m_selected_folder ? m_selected_folder->full_path : "";

    m_root = AssetTreeNode{};
    m_root.full_path = string(BAK3D_ASSETS_DIR);
    const size_t root_folder_index = m_root.full_path.find_last_of('/');
    m_root.name = m_root.full_path.substr(root_folder_index + 1);
    insert_to_tree(ResourceManager::Models);
    insert_to_tree(ResourceManager::Textures);
    insert_to_tree(ResourceManager::Materials);
    m_last_asset_count = current_assets_count;
}
