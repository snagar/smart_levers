// smart_levers - the step strip at the top of the main window

#include "shared/ui/Steps.h"

#include <string>

#include "imgui.h"

#include "shared/ui/Theme.h"

namespace sl::ui {

// Draws the steps; returns the one clicked.
int ui_step_strip_cai(const Step* steps, int count, int current)
{
    int next = -1;                                   // the first step not done: what to do next
    for (int i = 0; i < count && next < 0; ++i)
        if (!steps[i].done && steps[i].enabled)
            next = i;
    int clicked = -1;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float h = ImGui::GetFrameHeight();
    const float badge = ImGui::GetTextLineHeight() * 0.9f;
    const float pad = 6.0f;
    for (int i = 0; i < count; ++i) {
        const Step& step = steps[i];
        if (i > 0) {
            ImGui::SameLine(0.0f, 4.0f);
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled(">");
            ImGui::SameLine(0.0f, 4.0f);
        }
        const ImVec2 textSize = ImGui::CalcTextSize(step.label);
        const ImVec2 size(pad + badge + 4.0f + textSize.x + pad, h);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::PushID(i);
        ImGui::BeginDisabled(!step.enabled);
        if (ImGui::InvisibleButton("##step", size))
            clicked = i;
        ImGui::EndDisabled();
        const bool hovered = step.enabled && ImGui::IsItemHovered();
        if (!step.enabled && step.whyOff && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", step.whyOff);
        ImGui::PopID();
        const ImVec2 end(pos.x + size.x, pos.y + size.y);
        const bool isCurrent = i == current;
        // Disabled: light and flat, near the window. Enabled: a darker grey. Current: enabled + the blue outline.
        const ImVec4 kOffBg = {0.800f, 0.810f, 0.860f, 1.0f}, kOnBg = {0.600f, 0.615f, 0.690f, 1.0f};
        const ImVec4 kOffText = {0.520f, 0.535f, 0.600f, 1.0f};
        draw->AddRectFilled(pos, end, ImGui::GetColorU32(step.enabled ? kOnBg : kOffBg), 4.0f);
        if (isCurrent)
            draw->AddRect(pos, end, ImGui::GetColorU32(theme::kButton), 4.0f, 0, 2.0f);
        else if (i == next)
            draw->AddRect(pos, end, ImGui::GetColorU32(theme::kChanged), 4.0f, 0, 2.0f);
        else if (hovered)
            draw->AddRect(pos, end, ImGui::GetColorU32(theme::kButton), 4.0f, 0, 1.0f);
        // The badge: a green tick when done, else the number.
        const ImVec2 c(pos.x + pad + badge * 0.5f, pos.y + h * 0.5f);
        const float r = badge * 0.5f;
        const ImU32 white = ImGui::GetColorU32(theme::kTextOnColor);
        if (step.done) {
            draw->AddCircleFilled(c, r, ImGui::GetColorU32(theme::kSaved));
            const float k = r * 0.5f;
            draw->AddLine(ImVec2(c.x - k, c.y), ImVec2(c.x - k * 0.2f, c.y + k * 0.8f), white, 2.0f);
            draw->AddLine(ImVec2(c.x - k * 0.2f, c.y + k * 0.8f), ImVec2(c.x + k, c.y - k * 0.7f), white, 2.0f);
        } else {
            if (step.enabled)
                draw->AddCircleFilled(c, r, ImGui::GetColorU32(theme::kTextDim));
            else
                draw->AddCircle(c, r - 0.5f, ImGui::GetColorU32(kOffText), 0, 1.5f);   // hollow: not available
            const std::string number = std::to_string(i + 1);
            ImFont* font = ImGui::GetFont();
            const float fs = ImGui::GetFontSize() * 0.75f;
            const ImVec2 ns = font->CalcTextSizeA(fs, 1000.0f, 0.0f, number.c_str());
            draw->AddText(font, fs, ImVec2(c.x - ns.x * 0.5f, c.y - ns.y * 0.5f), step.enabled ? white : ImGui::GetColorU32(kOffText),
                          number.c_str());
        }
        draw->AddText(ImVec2(pos.x + pad + badge + 4.0f, pos.y + (h - textSize.y) * 0.5f),
                      ImGui::GetColorU32(step.enabled ? theme::kText : kOffText), step.label);
    }
    return clicked;
}

} // namespace sl::ui
