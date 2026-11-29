// smart_levers - step 4, Check live: raw axis -> output per engine, and whether X-Plane follows

#include "live/LivePage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "shared/engine/Axes.h"
#include "shared/engine/ThrottleWriter.h"
#include "shared/levers/LeverMath.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Fonts.h"
#include "shared/settings/Settings.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"

namespace sl::pages {

LivePage::LivePage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void LivePage::ui_draw_cai()
{
    const float leftW = std::max(ui::Px_cai(190.0f), ImGui::GetContentRegionAvail().x * 0.36f);
    ImGui::BeginChild("##liveLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_levers_cai();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##liveRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ui_engines_cai();
    ImGui::EndChild();
}

// The levers and the takeover.
void LivePage::ui_levers_cai()
{
    const profile::Profile* p = mCtx.profiles.Active_cai();
    const engine::ThrottleStatus& status = mCtx.throttles.Status_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Hardware");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Each lever: the raw value X-Plane reads (thin bar) and the position after Reversed and the "
                           "dead zone (green). Move the levers and watch the engines on the right.");
    if (!p || p->AttachedLevers_cai() == 0)
        ui::ui_wrapped_text_cai("No levers in the profile in use (steps 1 and 2).", &ui::theme::kTextDim);
    const std::vector<float>& axes = mCtx.axes.Values_cai();
    if (p) {
        for (const profile::Lever& lever : p->levers) {
            if (lever.axis < 0)
                continue;                                     // detached: drives nothing
            const float raw = lever.axis >= 0 && lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
            ImGui::TextUnformatted(lever.name.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("raw %.3f", raw);
            ui::ui_bar_cai(raw, 0.0f, ui::theme::kButtonOff);
            ui::ui_bar_cai(levers::Position_cai(raw, lever.reversed, lever.deadZone), 0.0f, ui::theme::kSaved);
        }
    }
    ImGui::Separator();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Taken over");
    fonts::PopRole_cai();
    ui::ui_state_mark_cai(status.taking);
    ImGui::SameLine();
    ImGui::TextUnformatted(status.taking ? "throttles (override_throttles)" : "nothing");
    if (status.taking && status.overrideWasOn)
        ui::ui_wrapped_text_cai(ICON_FA_EXCLAMATION_TRIANGLE " The throttle override was already on: another plugin may write the "
                                "throttles too.",
                                &ui::theme::kChangedText);
    if (!status.available)
        ui::ui_wrapped_text_cai("This X-Plane lacks a throttle dataref: nothing is written (see the log).", &ui::theme::kErrorText);
    if (!status.taking && !mCtx.settings.paused) {
        const char* why = !p ? "No profile in use (step 1)."
                          : !mCtx.profiles.Confirmed_cai() ? "Waiting for \"Activate profile on this aircraft\" (step 1)."
                          : p->ActiveMappings_cai() == 0 ? "No throttle mapping is on with an engine (step 3)."
                                                          : "Not running.";
        ui::ui_wrapped_text_cai(why, &ui::theme::kChangedText);
    }
    ImGui::Spacing();
    if (mCtx.settings.paused) {
        if (ui::ui_color_button_cai(ICON_FA_PLAY "  Resume", ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kSaved))
            mCtx.setPaused(false);
    } else if (ui::ui_color_button_cai(ICON_FA_PAUSE "  Pause - give the levers back", ImVec2(ImGui::GetContentRegionAvail().x, 0),
                                       ui::theme::kError)) {
        mCtx.setPaused(true);
    }
}

// The engine bars.
void LivePage::ui_engines_cai()
{
    const engine::ThrottleStatus& status = mCtx.throttles.Status_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Throttle per engine");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("What Smart Levers writes to each engine this frame. Under the bar: \"ok\" when X-Plane keeps it; "
                           "\"held N/s\" when something else moved it back N times in the last second - the aircraft's own "
                           "plugin, or an axis still bound in X-Plane. \"X-Plane\": no mapping drives it, it follows its "
                           "cockpit lever.");
    const int engines = std::max(1, status.engines);
    const float spacing = 6.0f;
    const float colW = std::clamp((ImGui::GetContentRegionAvail().x - spacing * static_cast<float>(engines - 1)) / static_cast<float>(engines),
                                  ui::Px_cai(28.0f), ui::Px_cai(70.0f));
    const float barH = std::max(ui::Px_cai(40.0f), ImGui::GetContentRegionAvail().y - ImGui::GetTextLineHeightWithSpacing() * 3.0f - 8.0f);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    for (int i = 0; i < engines; ++i) {
        const std::size_t e = static_cast<std::size_t>(i);
        const float x = origin.x + static_cast<float>(i) * (colW + spacing);
        const float barW = std::min(ui::Px_cai(26.0f), colW);
        const ImVec2 top(x + (colW - barW) * 0.5f, origin.y);
        const ImVec2 bottom(top.x + barW, origin.y + barH);
        draw->AddRectFilled(top, bottom, ImGui::GetColorU32(ui::theme::kListRowLine), 3.0f);
        const bool mapped = status.taking && status.mapped[e];
        const float value = status.taking ? std::clamp(status.written[e], 0.0f, 1.0f) : 0.0f;
        if (status.taking) {
            const ImVec4 fill = mapped ? (status.heldPerSecond[e] > 0 ? ui::theme::kChanged : ui::theme::kSaved) : ui::theme::kButtonOff;
            draw->AddRectFilled(ImVec2(top.x, bottom.y - barH * value), bottom, ImGui::GetColorU32(fill), 3.0f);
        }
        ImGui::SetCursorScreenPos(ImVec2(x, bottom.y + 4.0f));
        ImGui::PushID(i);
        ImGui::BeginGroup();
        ui::ui_text_ellipsis_cai(fmt::format("Eng {}", i + 1), colW);
        ui::ui_text_ellipsis_cai(status.taking ? fmt::format("{:.0f} %", value * 100.0f) : std::string("-"), colW, &ui::theme::kTextDim);
        if (!status.taking)
            ui::ui_text_ellipsis_cai("", colW);
        else if (!mapped)
            ui::ui_text_ellipsis_cai("X-Plane", colW, &ui::theme::kTextDim);
        else if (status.heldPerSecond[e] > 0)
            ui::ui_text_ellipsis_cai(fmt::format("! held {}/s", status.heldPerSecond[e]), colW, &ui::theme::kChangedText);
        else if (status.drivers[e] > 1)
            ui::ui_text_ellipsis_cai("! 2 levers", colW, &ui::theme::kChangedText);
        else
            ui::ui_text_ellipsis_cai(ICON_FA_CHECK " ok", colW, &ui::theme::kSavedText);
        ImGui::EndGroup();
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + barH + ImGui::GetTextLineHeightWithSpacing() * 3.0f + 6.0f));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    bool held = false;
    for (int i = 0; i < engines; ++i)
        held = held || (status.taking && status.mapped[static_cast<std::size_t>(i)] && status.heldPerSecond[static_cast<std::size_t>(i)] > 0);
    if (held)
        ui::ui_wrapped_text_cai(ICON_FA_EXCLAMATION_TRIANGLE " Something else moves a throttle back: the aircraft's own plugin, or an "
                                "axis still bound in X-Plane. The Dataref finder (later build) will show what the aircraft uses.",
                                &ui::theme::kChangedText);
}

} // namespace sl::pages
