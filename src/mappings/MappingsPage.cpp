// smart_levers - step 3, Mappings: what each lever drives, on which engines

#include "mappings/MappingsPage.h"

#include <algorithm>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "SharedInfo.h"
#include "shared/engine/Axes.h"
#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Utils.h"

namespace sl::pages {

namespace {

// The lever's throttle mapping (made when missing).
profile::Mapping& Throttle_cai(profile::Lever& lever)
{
    for (profile::Mapping& m : lever.mappings)
        if (m.kind == profile::Kind::Throttle)
            return m;
    lever.mappings.push_back(profile::Mapping{});
    return lever.mappings.back();
}

// Engines first..last (1-based).
std::vector<int> Range_cai(int first, int last)
{
    std::vector<int> engines;
    for (int e = first; e <= last; ++e)
        engines.push_back(e);
    return engines;
}

} // namespace

MappingsPage::MappingsPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void MappingsPage::ui_draw_cai()
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a profile and press \"Use on this aircraft\" (step 1).", &ui::theme::kChangedText);
        if (ui::ui_button_cai("Go to step 1"))
            mCtx.show(Page::Profiles);
        return;
    }
    if (!p->FindLever_cai(mCtx.selectedLever))
        mCtx.selectedLever = p->levers.empty() ? std::string() : p->levers.front().id;
    const float leftW = std::max(130.0f, ImGui::GetContentRegionAvail().x * 0.26f);
    ImGui::BeginChild("##leversLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_levers_cai(*p);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##leverRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    profile::Lever* lever = p->FindLever_cai(mCtx.selectedLever);
    if (lever)
        ui_lever_cai(*p, *lever);
    else
        ui::ui_wrapped_text_cai("No levers yet. Press \"+ Add a lever\" and move one.", &ui::theme::kTextDim);
    ImGui::EndChild();
}

// The levers list.
void MappingsPage::ui_levers_cai(profile::Profile& p)
{
    ImGui::TextUnformatted("Levers");
    ImGui::SameLine();
    ui::ui_help_marker_cai("The physical levers of this profile. Pick one to set what it drives.");
    const float bottom = ImGui::GetFrameHeightWithSpacing() * 2.0f + 4.0f;
    ImGui::BeginChild("##leverList", ImVec2(0.0f, -bottom));
    for (const profile::Lever& lever : p.levers) {
        ImGui::PushID(lever.id.c_str());
        if (ImGui::Selectable(lever.name.c_str(), lever.id == mCtx.selectedLever)) {
            mCtx.selectedLever = lever.id;
            mConfirmRemove = false;
        }
        ImGui::TextDisabled("  axis %d", lever.axis);
        ImGui::PopID();
    }
    ImGui::EndChild();
    if (ui::ui_button_cai("+ Add a lever", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
        mCtx.show(Page::Levers);
    const bool picked = p.FindLever_cai(mCtx.selectedLever) != nullptr;
    if (!mConfirmRemove) {
        if (ui::ui_color_button_cai("Remove", ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kError, picked))
            mConfirmRemove = true;
    } else if (ui::ui_color_button_cai("Sure? Remove", ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kError, picked)) {
        LOG_INFO("lever {} removed", mCtx.selectedLever);
        p.RemoveLever_cai(mCtx.selectedLever);
        mCtx.profiles.MarkChanged_cai();
        mCtx.selectedLever.clear();
        mConfirmRemove = false;
    }
}

// The picked lever.
void MappingsPage::ui_lever_cai(profile::Profile& p, profile::Lever& lever)
{
    const int engines = mCtx.profiles.Aircraft_cai().engines > 0 ? mCtx.profiles.Aircraft_cai().engines : info::kMaxEngines;
    // The name.
    if (mNameFor != lever.id) {
        std::snprintf(mName, sizeof(mName), "%s", lever.name.c_str());
        mNameFor = lever.id;
    }
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::InputText("##name", mName, sizeof(mName))) {
        const std::string name(Utils::Trim_cai(mName));
        if (!name.empty() && name != lever.name) {
            lever.name = name;
            mCtx.profiles.MarkChanged_cai();
        }
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("axis %d", lever.axis);
    ImGui::SameLine();
    if (ImGui::Checkbox("Reversed", &lever.reversed))
        mCtx.profiles.MarkChanged_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("The hardware reads backwards: forward gives smaller numbers. For everything this lever drives.");
    // Dead zone and the live position.
    const std::vector<float>& axes = mCtx.axes.Values_cai();
    const float raw = lever.axis >= 0 && lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
    const float position = levers::Position_cai(raw, lever.reversed, lever.deadZone);
    int deadZone = static_cast<int>(lever.deadZone * 100.0f + 0.5f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Dead zone");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(90.0f);
    if (ImGui::SliderInt("##deadZone", &deadZone, 0, 20, "%d %%")) {
        lever.deadZone = static_cast<float>(deadZone) / 100.0f;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    ui::ui_help_marker_cai("At each end of the travel: the lever reads 0 % near idle and 100 % near full, so it reaches both "
                           "even when the hardware does not quite.");
    ImGui::SameLine();
    ui::ui_bar_cai(position, 0.0f, ui::theme::kSaved);
    ImGui::Separator();

    // What it drives.
    ImGui::TextDisabled("Drives");
    ImGui::SameLine();
    ui::ui_help_marker_cai("Switch a row on, then click the engine badges it drives. Filled = driven. Invert turns this one "
                           "output around (forward gives less).");
    ui_throttle_row_cai(lever, engines);
    ImGui::TextDisabled("Reverse, prop and mixture: in a later build.");
    ImGui::SameLine();
    ui::ui_help_marker_cai("X-Plane has no override for the prop and mixture levers. To map them here, un-bind those axes in "
                           "X-Plane's joystick settings first (or use an X-Plane joystick profile without them), otherwise "
                           "X-Plane and Smart Levers fight over the lever.");
    // Group presets.
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Share the engines:");
    ImGui::SameLine();
    const int count = static_cast<int>(p.levers.size());
    if (ui::ui_button_cai("Split", ImVec2(0, 0), count > 0)) {
        for (int k = 0; k < count; ++k) {
            const int first = k * engines / count + 1, last = (k + 1) * engines / count;
            profile::Mapping& m = Throttle_cai(p.levers[static_cast<std::size_t>(k)]);
            m.engines = Range_cai(first, last);
            m.enabled = !m.engines.empty();
        }
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("One each", ImVec2(0, 0), count > 0)) {
        for (int k = 0; k < count; ++k) {
            profile::Mapping& m = Throttle_cai(p.levers[static_cast<std::size_t>(k)]);
            m.engines = k < engines ? std::vector<int>{k + 1} : std::vector<int>{};
            m.enabled = !m.engines.empty();
        }
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("All on this lever")) {
        for (profile::Lever& other : p.levers)
            Throttle_cai(other).engines.clear();
        profile::Mapping& m = Throttle_cai(lever);
        m.engines = Range_cai(1, engines);
        m.enabled = true;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    ui::ui_help_marker_cai("Split: the engines in groups, one group per lever, in order (2 levers, 4 engines: 1-2 and 3-4). "
                           "One each: lever 1 > engine 1, lever 2 > engine 2... All on this lever: this lever drives every "
                           "engine, the others none. Click the badges to change any group afterwards.");
    ui_save_bar_cai(p, engines);
}

// The throttle row of `lever`.
void MappingsPage::ui_throttle_row_cai(profile::Lever& lever, int engines)
{
    profile::Mapping& m = Throttle_cai(lever);
    ImGui::PushID("throttle");
    if (ui::ui_switch_cai("##on", m.enabled))
        mCtx.profiles.MarkChanged_cai();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Throttle");
    ImGui::SameLine(ImGui::GetCursorPosX() + 8.0f);
    int highest = engines;
    for (int e : m.engines)
        highest = std::max(highest, e);
    for (int e = 1; e <= highest; ++e) {
        const bool on = std::find(m.engines.begin(), m.engines.end(), e) != m.engines.end();
        const bool exists = e <= engines;
        if (e > 1)
            ImGui::SameLine(0.0f, 3.0f);
        if (ImGui::GetContentRegionAvail().x < ImGui::GetFrameHeight() + 4.0f)
            ImGui::NewLine();
        ImGui::PushID(e);
        if (ui::ui_engine_badge_cai("##engine", e, on, exists || on)) {
            if (on)
                std::erase(m.engines, e);
            else {
                m.engines.push_back(e);
                std::sort(m.engines.begin(), m.engines.end());
            }
            mCtx.profiles.MarkChanged_cai();
        }
        ImGui::PopID();
    }
    ImGui::Indent(ImGui::GetFrameHeight() * 1.9f + 8.0f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Target: X-Plane throttle");
    ImGui::SameLine();
    ui::ui_help_marker_cai("Writes X-Plane's own throttle (ENGN_thro_use with the throttle override, and the cockpit lever "
                           "throttle_ratio). Picking another dataref, for aircraft with their own throttle, comes in a later "
                           "build (the Dataref finder).");
    ImGui::SameLine();
    if (ImGui::Checkbox("Invert", &m.invert))
        mCtx.profiles.MarkChanged_cai();
    ImGui::Unindent(ImGui::GetFrameHeight() * 1.9f + 8.0f);
    ImGui::PopID();
}

// Save / Revert and the conflicts line.
void MappingsPage::ui_save_bar_cai(profile::Profile& p, int engines)
{
    // Engines driven by two levers: the last one wins - say so.
    const levers::EngineOutputs out = levers::Compute_cai(p, profile::Kind::Throttle, std::vector<float>(1000, 0.0f), engines);
    std::string twice;
    for (int e = 0; e < engines; ++e)
        if (out.drivers[static_cast<std::size_t>(e)] > 1)
            twice += fmt::format(" {}", e + 1);
    if (!twice.empty())
        ui::ui_wrapped_text_cai(fmt::format(ICON_FA_EXCLAMATION_TRIANGLE " Engine{} driven by two levers:{} (the last lever wins)",
                                            twice.size() > 2 ? "s" : "", twice),
                                &ui::theme::kChangedText);
    const float w = ImGui::CalcTextSize("Revert").x + 24.0f;
    const float saveW = ImGui::CalcTextSize("Save profile").x + 24.0f;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - w - saveW - ImGui::GetStyle().ItemSpacing.x));
    const bool changed = mCtx.profiles.Changed_cai();
    if (ui::ui_button_cai("Revert", ImVec2(w, 0), changed)) {
        std::string error;
        if (mCtx.profiles.RevertActive_cai(error))
            mCtx.Say_cai("Changes dropped");
        else
            mCtx.Say_cai(error, true);
        mNameFor.clear();
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai("Save profile", ImVec2(saveW, 0), changed ? ui::theme::kChanged : ui::theme::kSaved, changed)) {
        std::string error;
        if (mCtx.profiles.SaveActive_cai(error))
            mCtx.Say_cai(fmt::format("Saved \"{}\"", p.name));
        else
            mCtx.Say_cai(error, true);
    }
}

} // namespace sl::pages
