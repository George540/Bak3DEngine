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

#include "console.h"

#include <imgui_internal.h>
#include "imgui_b3d_extensions.h"
#include "Core/logger.h"

using namespace std;

namespace
{
    int log_filter_mask =
        static_cast<int>(LogLevel::Log_Info) |
        static_cast<int>(LogLevel::Log_Warning) |
        static_cast<int>(LogLevel::Log_Error);

    char search_buffer[64] = "";

    void draw_log_filter_button(const char* label, LogLevel log_level, const ImVec2& size, const ImVec4& base_color)
    {
        const bool enabled = (log_filter_mask & static_cast<int>(log_level)) != 0;

        // Lighten color if active
        ImVec4 color = base_color;
        if (enabled)
        {
            color.x = ImMin(color.x + B3D_DEFAULT_BUTTON_LIGHTEN_BOOST, 1.0f);
            color.y = ImMin(color.y + B3D_DEFAULT_BUTTON_LIGHTEN_BOOST, 1.0f);
            color.z = ImMin(color.z + B3D_DEFAULT_BUTTON_LIGHTEN_BOOST, 1.0f);
        }

        if (ImGuiB3D::ColoredButton(label, size, color))
        {
            log_filter_mask ^= static_cast<int>(log_level);
        }
    }

    void draw_colored_log_entry(const LogEntry& log_entry)
    {
        const string& header = log_entry.header_buffer;
        const size_t time_tag_separator = header.find("][");
        const size_t tag_end = time_tag_separator == string::npos ? string::npos : header.find("] ", time_tag_separator + 2);
        const size_t file_start = tag_end == string::npos ? string::npos : tag_end + 2;
        const size_t file_line_end = file_start == string::npos ? string::npos : header.rfind(" - ");

        ImVec4 message_color = B3D_COLOR_WHITE;
        switch (log_entry.log_level)
        {
            case LogLevel::Log_Warning:
                message_color = B3D_COLOR_YELLOW;
                break;
            case LogLevel::Log_Error:
                message_color = B3D_COLOR_RED;
                break;
            case LogLevel::Log_Info:
            case LogLevel::Log_Max:
            default:
                break;
        }

        if (file_start == string::npos || file_line_end == string::npos)
        {
            ImGui::TextColored(B3D_COLOR_ORANGE, "%s", header.c_str());
            ImGui::SameLine(0.0f, 0.0f);
        }
        else
        {
            ImGui::TextColored(B3D_COLOR_ORANGE, "%.*s", static_cast<int>(file_start), header.c_str());
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::TextColored(B3D_COLOR_CYAN, "%.*s", static_cast<int>(file_line_end - file_start), header.c_str() + file_start);
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::TextColored(B3D_COLOR_ORANGE, "%s", header.c_str() + file_line_end);
            ImGui::SameLine(0.0f, 0.0f);
        }

        ImGui::PushStyleColor(ImGuiCol_Text, message_color);
        ImGui::TextWrapped("%s", log_entry.log_buffer.c_str());
        ImGui::PopStyleColor();
    }
}

Console::Console() : EditorPanel("Logger")
{
    m_flags |= ImGuiWindowFlags_HorizontalScrollbar;
}

void Console::begin_frame()
{
    EditorPanel::begin_frame();
}

void Console::update()
{
    EditorPanel::update();

    ImGuiB3D::SeparatorWithSpacing(1);

    draw_log_table();
}

void Console::end_frame()
{
    EditorPanel::end_frame();
}

void Console::draw_toolbar()
{
    const string count_text = to_string(Logger::get_log_entries().size()) + "/" + to_string(MAX_LOG_ENTRIES);

    ImGui::SameLine();

    draw_log_filter_button("Info", LogLevel::Log_Info, B3D_DEFAULT_BUTTON_SIZE, B3D_COLOR_GRAY);

    ImGui::SameLine();

    draw_log_filter_button("Warning", LogLevel::Log_Warning, B3D_DEFAULT_BUTTON_SIZE, B3D_COLOR_OLIVE);

    ImGui::SameLine();

    draw_log_filter_button("Error", LogLevel::Log_Error, B3D_DEFAULT_BUTTON_SIZE, B3D_COLOR_DARK_RED);

    ImGui::SameLine();

    // Log count tracker
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);
    ImGuiB3D::ColoredButton(count_text.c_str(), B3D_DEFAULT_BUTTON_SIZE, B3D_COLOR_DARK_GRAY);
    ImGui::PopStyleVar();

    ImGui::SameLine();

    // Clear button
    if (ImGuiB3D::ColoredButton("Clear"))
    {
        Logger::clear_log_entries();
    }

    ImGui::SameLine();

    // Search bar
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##log_filter", "Filter logs by search...", search_buffer, IM_ARRAYSIZE(search_buffer));
}

void Console::draw_log_table()
{
    // Log table entries
    ImGui::BeginTable("##console_text", 1, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_ScrollY);
    {
        for (const auto& log_entry : Logger::get_log_entries())
        {
            if (search_buffer[0] != '\0' && !ImGuiB3D::StringContainsIgnoreCase(log_entry.full_text, string(search_buffer)))
            {
                continue;
            }

            if (const int level_bit = static_cast<int>(log_entry.log_level); (level_bit & log_filter_mask) == 0)
            {
                continue;
            }
            
            ImGui::TableNextRow(ImGuiTableRowFlags_None, 25.0f);
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();

            draw_colored_log_entry(log_entry);
        }

        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        {
            ImGui::SetScrollHereY(1.0f);
        }
    }
    ImGui::EndTable();
}
