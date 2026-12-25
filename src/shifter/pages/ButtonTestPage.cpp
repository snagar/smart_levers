// smart_levers - Button Shifter step 3, Test: "Find my button"

#include "shifter/pages/ButtonTestPage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"
#include "XPLMProcessing.h"

#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/model/ButtonProfileSet.h"

namespace sl::shifter {

namespace {

constexpr double kLitSeconds = 2.0;     // a pressed slot stays lit this long

} // namespace

ButtonTestPage::ButtonTestPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void ButtonTestPage::ui_draw_cai()
{
    const ButtonProfile* p = mCtx.buttons.Active_cai();
    if (!p || p->sets.empty()) {
        ui::ui_wrapped_text_cai("First pick a button profile and press Activate (step 1).", &ui::theme::kChangedText);
        return;
    }
    ui::ui_profile_line_cai(p->name, "Find my button: press a hardware button, its slot lights up.");
    ui_set_line_cai(static_cast<int>(p->sets.size()));
    // The last press, under the grid.
    const int last = mCtx.buttonRunner.LastSlot_cai();
    const double ago = XPLMGetElapsedTime() - mCtx.buttonRunner.LastSlotAt_cai();
    const float lineH = ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("##grid", ImVec2(0.0f, -lineH));
    ui_grid_cai(mCtx.buttonRunner.Set_cai() - 1);
    ImGui::EndChild();
    ImGui::AlignTextToFramePadding();
    if (last > 0)
        ImGui::TextUnformatted(fmt::format("Last pressed: slot {:02} (smart_levers/button/{:02}), {:.0f} s ago", last, last, ago).c_str());
    else
        ImGui::TextDisabled("No slot button pressed yet. Press one of yours.");
    ImGui::SameLine();
    ui::ui_help_marker_cai("Nothing lights up? Bind the button in X-Plane: Settings > Joystick > Buttons, press your "
                           "button, then search for smart_levers/button and pick the slot (01 .. 16).\n\n"
                           "A slot lit with a dot was pressed in the last 2 seconds; a filled tile is held (Repeat or "
                           "Hold). Click a tile to edit that slot.");
}

// The set line.
void ButtonTestPage::ui_set_line_cai(int sets)
{
    const ButtonProfile* p = mCtx.buttons.Active_cai();
    const int set = mCtx.buttonRunner.Set_cai();
    const float icon = ImGui::GetFrameHeight();
    if (ui::ui_square_icon_button_cai("##prev", ICON_FA_CHEVRON_LEFT, icon, sets > 1))
        mCtx.buttonRunner.Shift_cai().Previous_cai(sets);
    ui::ui_tip_cai("The set before (as smart_levers/set/previous).");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    fonts::PushRole_cai(fonts::Role::Bold);
    ImGui::TextUnformatted(fmt::format("Set {} of {}: {}", set, sets, p->sets[static_cast<std::size_t>(set - 1)].name).c_str());
    fonts::PopRole_cai();
    ImGui::SameLine();
    if (ui::ui_square_icon_button_cai("##next", ICON_FA_CHEVRON_RIGHT, icon, sets > 1))
        mCtx.buttonRunner.Shift_cai().Next_cai(sets);
    ui::ui_tip_cai("The next set (as smart_levers/set/next).");
    ImGui::SameLine();
    ui::ui_help_marker_cai("The set in use decides what each slot does. Your set buttons (smart_levers/set/next, "
                           "previous, set_N, hold_N) change it here too.");
}

// The 4 x 4 grid.
void ButtonTestPage::ui_grid_cai(int setIndex)
{
    const ButtonProfile* p = mCtx.buttons.Active_cai();
    const ButtonSet& set = p->sets[static_cast<std::size_t>(std::clamp(setIndex, 0, static_cast<int>(p->sets.size()) - 1))];
    const ImGuiStyle& style = ImGui::GetStyle();
    const float gap = style.ItemSpacing.x;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float tileW = (avail.x - gap * 3.0f) / 4.0f;
    const float tileH = std::max(ImGui::GetTextLineHeight() * 2.6f, (avail.y - style.ItemSpacing.y * 3.0f) / 4.0f);
    const double now = XPLMGetElapsedTime();
    const int last = mCtx.buttonRunner.LastSlot_cai();
    const bool recent = last > 0 && now - mCtx.buttonRunner.LastSlotAt_cai() < kLitSeconds;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    for (int s = 1; s <= kSlots; ++s) {
        if ((s - 1) % 4 != 0)
            ImGui::SameLine(0.0f, gap);
        const Action& a = set.slots[static_cast<std::size_t>(s - 1)];
        ImGui::PushID(s);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##tile", ImVec2(tileW, tileH)) && mOpenSlot) {
            mOpenSlot(setIndex, s);
            mCtx.show(Page::ButtonSets);
        }
        const bool hovered = ImGui::IsItemHovered();
        const std::string summary = ActionSummary_cai(a);
        if (hovered)
            ImGui::SetTooltip("smart_levers/button/%02d\n%s\nClick to edit.", s, summary.empty() ? "nothing" : summary.c_str());
        const ImVec2 max(min.x + tileW, min.y + tileH);
        const bool lit = recent && s == last;
        const bool held = mCtx.buttonRunner.IsHeld_cai(s);
        const float round = 6.0f;
        // Held: filled blue; else the panel colour. Lit: a thick orange outline and a dot (shapes, not colour alone).
        const ImVec4 fill = held ? ui::theme::kButton : hovered ? ui::theme::kInputBg : ui::theme::kPopupBg;
        draw->AddRectFilled(min, max, ImGui::ColorConvertFloat4ToU32(fill), round);
        draw->AddRect(min, max, ImGui::ColorConvertFloat4ToU32(lit ? ui::theme::kChanged : ui::theme::kPanelBgDark), round, 0,
                      lit ? 4.0f : 1.0f);
        const ImU32 text = ImGui::ColorConvertFloat4ToU32(held ? ui::theme::kTextOnColor : ui::theme::kText);
        const ImU32 dim = ImGui::ColorConvertFloat4ToU32(held ? ui::theme::kTextOnColor : ui::theme::kTextDim);
        const float pad = 6.0f;
        fonts::PushRole_cai(fonts::Role::Bold);
        draw->AddText(ImVec2(min.x + pad, min.y + pad), text, fmt::format("{:02}", s).c_str());
        const float numberH = ImGui::GetTextLineHeight();
        fonts::PopRole_cai();
        if (lit) {
            const float r = numberH * 0.3f;
            draw->AddCircleFilled(ImVec2(max.x - pad - r, min.y + pad + numberH * 0.5f), r, ImGui::ColorConvertFloat4ToU32(ui::theme::kChanged));
        }
        // What it does, cut to the tile (the name's last part is the telling one).
        std::string what = a.kind == ActionKind::None ? std::string("-") : summary;
        if (a.kind != ActionKind::None) {
            const std::string& name = a.kind == ActionKind::Command ? a.command : a.dataref;
            const std::size_t slash = name.rfind('/');
            if (slash != std::string::npos && what.compare(0, name.size(), name) == 0)
                what = what.substr(slash + 1);
        }
        what = ui::EllipsisMiddle_cai(what, tileW - pad * 2.0f);
        draw->AddText(ImVec2(min.x + pad, min.y + pad + numberH + 2.0f), dim, what.c_str());
        ImGui::PopID();
    }
}

} // namespace sl::shifter
