// smart_levers - the command / dataref tree, drawn

#include "core/commands/NameTree.h"

#include <algorithm>
#include <cctype>
#include <vector>

#include "imgui.h"

#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"

namespace sl::ui {

namespace {

// One folder or entry; `open`: folders open (a filter is set). True when an entry was clicked.
bool ui_node_cai(const events::CommandList& list, const events::CommandNode& node, bool open, const std::vector<std::string>& words,
                 const std::string& current, std::string& picked)
{
    bool clicked = false;
    if (node.command < 0) {
        if (open)
            ImGui::SetNextItemOpen(true);
        if (ImGui::TreeNode(node.label.c_str())) {
            for (const events::CommandNode& child : node.children)
                clicked = ui_node_cai(list, child, open, words, current, picked) || clicked;
            ImGui::TreePop();
        }
        return clicked;
    }
    const events::CommandInfo& info = list.All_cai()[static_cast<std::size_t>(node.command)];
    ImGui::PushID(node.command);
    const ImVec2 start = ImGui::GetCursorPos();
    if (ImGui::Selectable("##entry", info.name == current, ImGuiSelectableFlags_AllowOverlap)) {
        picked = info.name;
        clicked = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s%s", info.name.c_str(), info.writable ? "" : "\n(read-only: cannot be set)");
    ImGui::SetCursorPos(start);
    ui_highlight_text_cai(node.label, words, ImGui::GetContentRegionAvail().x, info.writable ? nullptr : &theme::kTextDim);
    if (!info.type.empty()) {                              // a dataref: its type ("float[8]"), "ro" when read-only
        ImGui::SameLine();
        ImGui::TextDisabled("%s%s", info.type.c_str(), info.writable ? "" : " ro");
    }
    if (!info.description.empty()) {
        ImGui::SameLine();
        ui_text_ellipsis_cai(info.description, std::max(20.0f, ImGui::GetContentRegionAvail().x), &theme::kTextDim);
    }
    ImGui::PopID();
    return clicked;
}

} // namespace

// Text with the matching parts in bold.
void ui_highlight_text_cai(const std::string& text, const std::vector<std::string>& words, float width, const ImVec4* color)
{
    std::string shown = text;
    if (ImGui::CalcTextSize(shown.c_str()).x > width)       // too long: cut, then mark what still matches
        shown = EllipsisMiddle_cai(text, width);
    std::string lower = shown;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::vector<bool> bold(lower.size(), false);
    for (const std::string& w : words)
        for (std::size_t at = lower.find(w); !w.empty() && at != std::string::npos; at = lower.find(w, at + 1))
            std::fill(bold.begin() + static_cast<long>(at), bold.begin() + static_cast<long>(std::min(lower.size(), at + w.size())), true);
    if (color)
        ImGui::PushStyleColor(ImGuiCol_Text, *color);
    std::size_t i = 0;
    while (i < lower.size()) {
        std::size_t j = i;
        while (j < lower.size() && bold[j] == bold[i])
            ++j;
        if (i > 0)
            ImGui::SameLine(0.0f, 0.0f);
        if (bold[i])
            fonts::PushRole_cai(fonts::Role::Bold);
        ImGui::TextUnformatted(shown.c_str() + i, shown.c_str() + j);
        if (bold[i])
            fonts::PopRole_cai();
        i = j;
    }
    if (shown.empty())
        ImGui::TextUnformatted("");
    if (color)
        ImGui::PopStyleColor();
}

// Draws the filtered tree.
bool ui_name_tree_cai(const events::CommandList& list, const std::string& filter, const std::string& current, std::string& picked)
{
    const std::vector<std::string> words = events::CommandList::Words_cai(filter);
    const events::CommandNode tree = list.Tree_cai(filter);
    if (tree.children.empty()) {
        ImGui::TextDisabled("Nothing matches \"%s\".", filter.c_str());
        return false;
    }
    bool clicked = false;
    for (const events::CommandNode& child : tree.children)
        clicked = ui_node_cai(list, child, !words.empty(), words, current, picked) || clicked;
    return clicked;
}

} // namespace sl::ui
