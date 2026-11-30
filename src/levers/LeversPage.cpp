// smart_levers - step 2, Levers: collect every physical lever of the profile, then go on to mapping

#include "levers/LeversPage.h"

#include <cstring>
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "extensions/TimedTooltip/imgui_tooltip_ext.h"
#include "IconsFontAwesome5.h"

#include "SharedInfo.h"
#include "shared/engine/Axes.h"
#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Fonts.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Utils.h"

namespace sl::pages {

namespace {

constexpr const char* kBoundHelp =
    "X-Plane still binds this axis (its joystick settings give it a role). Even with Smart Levers holding the "
    "throttles, X-Plane keeps moving the cockpit lever from it, and the two fight. In X-Plane's joystick settings, "
    "set this axis to none (or use an X-Plane joystick profile that does not set the throttles).";

constexpr float kNoise = 0.02f;            // an unbound axis this close to 0 that never moved is not shown

} // namespace

LeversPage::LeversPage(PageContext& context) : mCtx(context)
{
}

// Starts listening again.
void LeversPage::Restart_cai()
{
    mStart = true;
    mPicked = -1;
    if (const profile::Profile* p = mCtx.profiles.Active_cai())
        std::snprintf(mName, sizeof(mName), "%s", FreeName_cai(*p).c_str());
}

// The first free "Lever X" name.
std::string LeversPage::FreeName_cai(const profile::Profile& p) const
{
    for (char letter = 'A'; letter <= 'Z'; ++letter) {
        const std::string name = fmt::format("Lever {}", letter);
        if (!p.LeverNameTaken_cai(name))
            return name;
    }
    return fmt::format("Lever {}", p.levers.size() + 1);
}

// Why `axis` cannot be given now.
std::string LeversPage::WhyNot_cai(const profile::Profile& p, int axis) const
{
    if (axis < 0)
        return "move a lever";
    if (const profile::Lever* on = p.LeverOnAxis_cai(axis))
        return on->id == mSelected ? "its own axis" : "in use";
    if (mSelected.empty()) {
        const std::string name(Utils::Trim_cai(mName));
        if (name.empty())
            return "give a name";
        if (p.LeverNameTaken_cai(name))
            return "name in use";
    }
    return {};
}

// Draws the page.
void LeversPage::ui_draw_cai()
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a profile and press Update (step 1).", &ui::theme::kChangedText);
        if (ui::ui_button_cai("Go to step 1"))
            mCtx.show(Page::Profiles);
        return;
    }
    const ImVec2 pagePos = ImGui::GetWindowPos(), pageSize = ImGui::GetWindowSize();
    if (mName[0] == '\0')
        std::snprintf(mName, sizeof(mName), "%s", FreeName_cai(*p).c_str());
    if (!mSelected.empty() && !p->FindLever_cai(mSelected))
        mSelected.clear();
    const std::vector<float>& values = mCtx.axes.Values_cai();
    if (mStart) {
        mLearner.Start_cai(values);
        mStart = false;
    } else {
        mLearner.Feed_cai(values);
    }
    int best = mPicked >= 0 ? mPicked : mLearner.Best_cai(info::kLearnMinMove);
    // A found axis that is already a lever: the orange message shows 3 s, then it listens again.
    if (mPicked < 0 && best >= 0 && p->LeverOnAxis_cai(best)) {
        if (mTakenAxis != best) {
            mTakenAxis = best;
            mTakenSince = ImGui::GetTime();
        } else if (ImGui::GetTime() - mTakenSince > 3.0) {
            Restart_cai();
            best = -1;
        }
    } else {
        mTakenAxis = -1;
    }
    const int engines = mCtx.profiles.Aircraft_cai().engines;
    ui::ui_help_marker_cai("Add each hardware lever once: press \"+ New lever\", move the lever (the axis that moves "
                           "most is picked) and press \"+ Add\". Then the next one. When all are here, continue to mapping.\n\n"
                           "Detach takes the axis away from a lever but keeps its mappings and events. Pick the detached "
                           "lever later and move a lever to give it an axis again: nothing is lost. A detached lever can "
                           "also be deleted.\n\n"
                           "A lever used here must not be bound in X-Plane's joystick settings.",
                           fonts::kTitleSize);
    ImGui::SameLine();
    ui::ui_profile_line_cai(p->name, fmt::format("Add every physical lever you will use{}, then continue.",
                                                 engines > 0 ? fmt::format(" ({} engines on this aircraft)", engines) : std::string()));

    const float doneH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    const float leftW = std::max(ui::Px_cai(130.0f), ImGui::GetContentRegionAvail().x * 0.24f);
    ImGui::BeginChild("##leversLeft", ImVec2(leftW, -doneH), ImGuiChildFlags_Borders);
    ui_lever_list_cai(*p);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##leversRight", ImVec2(0.0f, -doneH), ImGuiChildFlags_Borders);
    ui_action_line_cai(*p, best);
    // The settings line: slimmer fields than the rest of the window.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 1.0f));
    if (profile::Lever* lever = mSelected.empty() ? nullptr : p->FindLever_cai(mSelected))
        ui_lever_header_cai(*p, *lever, best);
    else
        ui_new_header_cai(*p, best);
    ImGui::PopStyleVar();
    ImGui::Separator();
    ui_axes_cai(*p, best);
    ImGui::EndChild();

    // Done.
    const int attached = p->AttachedLevers_cai();
    const std::string done = attached == 0 ? std::string("Done: continue to mapping >  (add a lever first)")
                                           : fmt::format("Done: continue to mapping ({} lever{}) >", attached, attached == 1 ? "" : "s");
    if (ui::ui_color_button_cai(done.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kChanged, attached > 0)) {
        if (!p->FindLever_cai(mCtx.selectedLever))
            mCtx.selectedLever = p->levers.empty() ? std::string() : p->levers.front().id;
        mCtx.show(Page::Mappings);
    }
    ui_advanced_cai(*p, pagePos, pageSize);
}

// The levers list on the left.
void LeversPage::ui_lever_list_cai(profile::Profile& p)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Levers");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Click a name to update that lever: everything on the right is for it (name, Reversed, "
                           "Give an axis). Click another name to switch to it; click the same name again, or Exit update, "
                           "to go back to adding a new lever.\n\n"
                           ICON_FA_TRASH " before a name: delete the lever, with its mappings and events. Click it, then "
                           "click the red " ICON_FA_CHECK " again within 3 seconds to confirm.\n\n"
                           ICON_FA_UNLINK " before its axis: detach - the axis is taken away, the lever keeps its name, "
                           "mappings and events and drives nothing. Pick it and move a lever, then Give, to bring it back.\n\n"
                           "\"no axis\": a detached lever.");
    if (!mConfirmDelete.empty() && ImGui::GetTime() > mConfirmUntil)
        mConfirmDelete.clear();                            // "Sure?" timed out
    const float bottom = ImGui::GetFrameHeightWithSpacing() * 2.0f + 4.0f;
    ImGui::BeginChild("##leverList", ImVec2(0.0f, -bottom));
    fonts::PushRole_cai(fonts::Role::Tree);
    const float icon = ImGui::GetTextLineHeight() + 2.0f;      // the icons: a text line high
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    std::string remove, detach;
    std::string click;                                     // the lever name clicked: enter / switch / exit update
    bool onConfirm = false;                                // the click was on the red "Sure?" icon
    for (const profile::Lever& lever : p.levers) {
        ImGui::PushID(lever.id.c_str());
        // Delete: once to arm, again to confirm.
        const bool arming = mConfirmDelete == lever.id;
        if (ui::ui_square_icon_button_cai("##delete", arming ? ICON_FA_CHECK : ICON_FA_TRASH, icon, true,
                                          arming ? ui::theme::kError : ui::theme::kButtonOff)) {
            if (arming) {
                remove = lever.id;
            } else {
                mConfirmDelete = lever.id;
                mConfirmUntil = ImGui::GetTime() + 3.0;
            }
        }
        onConfirm = onConfirm || ImGui::IsItemHovered();
        ImGui::SameLine(0.0f, gap);
        if (ImGui::Selectable(arming ? fmt::format("{}  - sure?", lever.name).c_str() : lever.name.c_str(), lever.id == mSelected))
            click = lever.id;
        // The axis, with Detach before it.
        ImGui::Indent(icon + gap);
        fonts::PushRole_cai(fonts::Role::Regular);
        if (lever.axis >= 0) {
            if (ui::ui_square_icon_button_cai("##detach", ICON_FA_UNLINK, ImGui::GetTextLineHeight() + 2.0f))
                detach = lever.id;
            ImGui::SameLine(0.0f, gap);
            ImGui::TextDisabled("axis %d", lever.axis);
            if (mCtx.axes.Assignment_cai(lever.axis) > 0) {
                ImGui::SameLine();
                ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE);
            }
        } else {
            ImGui::TextColored(ui::theme::kChangedText, "no axis");
        }
        fonts::PopRole_cai();
        ImGui::Unindent(icon + gap);
        ImGui::PopID();
    }
    if (p.levers.empty())
        ImGui::TextDisabled("No levers yet.");
    fonts::PopRole_cai();
    ImGui::EndChild();
    // Update state: the same name again exits, another name switches to it.
    if (!click.empty()) {
        mSelected = click == mSelected ? std::string() : click;
        Restart_cai();
        mFocusName = mSelected.empty();
    }
    // + New lever (adding) or Exit update (a lever picked).
    const bool adding = mSelected.empty();
    if (ui::ui_color_button_cai(adding ? ICON_FA_PLUS " New lever" : ICON_FA_TIMES " Exit update",
                                ImVec2(ImGui::GetContentRegionAvail().x, 0), adding ? ui::theme::kSaved : ui::theme::kChanged)) {
        mSelected.clear();
        Restart_cai();
        mFocusName = true;
    }
    // A click anywhere else cancels "Sure?".
    if (!mConfirmDelete.empty() && remove.empty() && !onConfirm && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        mConfirmDelete.clear();
    // Changed after the list: it must not change while it is drawn.
    if (!detach.empty()) {
        profile::Lever* lever = p.FindLever_cai(detach);
        LOG_INFO("lever {} \"{}\" detached from axis {}", detach, lever ? lever->name : std::string(), lever ? lever->axis : -1);
        p.DetachLever_cai(detach);
        mCtx.profiles.MarkChanged_cai();
        mCtx.Say_cai("Detached: it keeps its mappings; pick it and move a lever to give it an axis again");
        mPicked = -1;
    }
    if (!remove.empty()) {
        const profile::Lever* lever = p.FindLever_cai(remove);
        LOG_INFO("lever {} \"{}\" deleted", remove, lever ? lever->name : std::string());
        mCtx.Say_cai(fmt::format("{} deleted", lever ? lever->name : std::string("Lever")));
        p.RemoveLever_cai(remove);
        mCtx.profiles.MarkChanged_cai();
        mConfirmDelete.clear();
        if (mSelected == remove) {
            mSelected.clear();
            Restart_cai();
        }
    }
    if (ui::ui_button_cai("Axes to log")) {
        mCtx.axes.WriteToLog_cai();
        mCtx.Say_cai("The axes are in smart_levers.log");
    }
    ImGui::SameLine();
    ui::ui_help_marker_cai("Writes every axis that is bound or not resting at 0 to smart_levers.log: its number, value, "
                           "X-Plane role number and X-Plane's reverse setting. Only for finding problems: send the log "
                           "when a lever is not found.");
}

// Line 1: help, status, Listen again, the action.
void LeversPage::ui_action_line_cai(profile::Profile& p, int best)
{
    ui::ui_help_marker_cai("Move a lever from one end to the other: the axis that moves most is found and picked. Or click "
                           "a row of the table to pick it. Axes that are already a lever (green) cannot be picked.\n\n"
                           "The circle arrow listens again from the levers as they are now.\n\n"
                           "The button on the right does what fits the item picked on the left:\n"
                           "- Add (no lever picked; press + New lever): adds the found axis as a new lever, with the "
                           "name below;\n"
                           "- Give (a lever picked): gives it the found axis, with its mappings and events. A lever "
                           "that had an axis leaves the old one.\n"
                           "It is grey while no axis is found, or when the axis or the name is already in use.");
    ImGui::SameLine();
    const ImGuiStyle& style = ImGui::GetStyle();
    const float h = ImGui::GetFrameHeight();
    // The status: the longest fixed part.
    const profile::Lever* taken = p.LeverOnAxis_cai(best);
    const profile::Lever* lever = mSelected.empty() ? nullptr : p.FindLever_cai(mSelected);
    std::string status;
    ImVec4 bg = ui::theme::kPopupBg, ink = ui::theme::kText;
    if (best < 0) {
        status = lever ? fmt::format(ICON_FA_DOT_CIRCLE " Listening for {}...", lever->name)
                       : std::string(ICON_FA_DOT_CIRCLE " Listening... move a lever");
    } else if (taken) {
        status = fmt::format(ICON_FA_EXCLAMATION_TRIANGLE " Axis {} is {}", best, taken->name);
        bg = ui::theme::kChanged;
        ink = ui::theme::kTextOnColor;
    } else {
        status = fmt::format(ICON_FA_CHECK " {} axis: {}", mPicked >= 0 ? "Picked" : "Found", best);
        if (lever)
            status += fmt::format(" > Give to {}", lever->name);
        bg = ui::theme::kSaved;
        ink = ui::theme::kTextOnColor;
    }
    // The action: a short button at the end; its label fits what is picked on the left.
    const char* action = !lever ? ICON_FA_PLUS " Add" : ICON_FA_LINK " Give";
    const float gap = style.ItemSpacing.x * 0.5f;
    const float actionW = ImGui::CalcTextSize(ICON_FA_LINK " Give").x + style.FramePadding.x * 2.0f;
    const float statusW = std::max(ui::Px_cai(80.0f), ImGui::GetContentRegionAvail().x - h - actionW - gap * 2.0f);
    ui::ui_status_strip_cai(status, bg, ink, statusW, h);
    // Listen again: an icon button.
    ImGui::SameLine(0.0f, gap);
    if (ui::ui_square_icon_button_cai("##listenAgain", ICON_FA_REDO, h))
        Restart_cai();
    ImGui::SameLine(0.0f, gap);
    // An axis X-Plane still binds: a first click asks "Sure?" (orange, 3 s), a second one does it.
    const bool bound = best >= 0 && mCtx.axes.Assignment_cai(best) > 0;
    if (mBoundConfirmAxis >= 0 && (mBoundConfirmAxis != best || ImGui::GetTime() > mBoundConfirmUntil))
        mBoundConfirmAxis = -1;
    const bool asking = bound && mBoundConfirmAxis == best;
    if (ui::ui_color_button_cai(asking ? ICON_FA_EXCLAMATION_TRIANGLE " Sure?##act" : action, ImVec2(actionW, h),
                                asking ? ui::theme::kChanged : ui::theme::kSaved, WhyNot_cai(p, best).empty())) {
        if (bound && !asking) {
            mBoundConfirmAxis = best;
            mBoundConfirmUntil = ImGui::GetTime() + 3.0;
            mCtx.Say_cai(fmt::format("Axis {} is bound in X-Plane: click again to use it anyway", best), true);
        } else {
            mBoundConfirmAxis = -1;
            AddLever_cai(p, best);
        }
    }
    if (lever && lever->axis >= 0 && best >= 0 && !bound)
        ImGui::TimedTooltip::Text("%s", fmt::format("{} leaves axis {} and takes axis {} (its mappings stay).", lever->name,
                                                    lever->axis, best).c_str());
    if (bound)
        ImGui::TimedTooltip::Text("%s", "This axis is bound in X-Plane's joystick settings: X-Plane and Smart Levers would fight over "
                                        "it. Click twice to use it anyway, or set it to none in X-Plane first.");
}

// The header for "+ New lever": name and Reversed.
void LeversPage::ui_new_header_cai(profile::Profile&, int)
{
    ui::ui_help_marker_cai("The name you give this physical lever (up to 20 characters), e.g. \"Throttle left\". It is how the "
                           "lever is shown on the left, in Mappings and in Check live. Each lever of a profile needs its "
                           "own name.");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Name:");
    ImGui::SameLine();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ui::Px_cai(110.0f));
    if (mFocusName) {
        ImGui::SetKeyboardFocusHere();
        mFocusName = false;
    }
    ImGui::InputText("##leverName", mName, info::kMaxLeverName + 1);
    ImGui::SameLine();
    ImGui::Checkbox("Reversed", &mReversed);
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Tick it when the hardware reads backwards (forward gives smaller numbers). For everything this "
                           "lever drives.");
}

// The header for a lever: name, Reversed, the axis and its position, Detach / Delete.
void LeversPage::ui_lever_header_cai(profile::Profile& p, profile::Lever& lever, int)
{
    // The name: edited in place, applied when it is free.
    if (mNameFor != lever.id) {
        std::snprintf(mRename, static_cast<std::size_t>(info::kMaxLeverName + 1), "%s", lever.name.c_str());
        mNameFor = lever.id;
    }
    ui::ui_help_marker_cai("The name of this physical lever (up to 20 characters). It is how the lever is shown on the left, "
                           "in Mappings and in Check live. Edit it here; a name another lever has is not taken.\n\n"
                           "An orange Name: means the lever needs attention:\n"
                           "- detached (no axis): it keeps its mappings and events and drives nothing. Move a lever, then Give;\n"
                           "- its axis is still bound in X-Plane: set it to none there, or detach it here (" ICON_FA_UNLINK ").");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    const bool bound = lever.axis >= 0 && mCtx.axes.Assignment_cai(lever.axis) > 0;
    if (lever.axis >= 0 && !bound)
        ImGui::TextUnformatted("Name:");
    else
        ImGui::TextColored(ui::theme::kChangedText, "Name:");     // orange: detached, or its axis bound in X-Plane
    ImGui::SameLine();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ui::Px_cai(110.0f));
    if (ImGui::InputText("##rename", mRename, info::kMaxLeverName + 1)) {
        const std::string name(Utils::Trim_cai(mRename));
        if (!name.empty() && name != lever.name && !p.LeverNameTaken_cai(name, lever.id)) {
            lever.name = name;
            mCtx.profiles.MarkChanged_cai();
        }
    }
    const std::string typed(Utils::Trim_cai(mRename));
    if (typed.empty() || p.LeverNameTaken_cai(typed, lever.id)) {
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ui::theme::kChangedText, "%s", typed.empty() ? "name?" : "name in use");
    }
    ImGui::SameLine();
    if (ImGui::Checkbox("Reversed", &lever.reversed))
        mCtx.profiles.MarkChanged_cai();
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Tick it when the hardware reads backwards (forward gives smaller numbers). For everything this "
                           "lever drives.");
    ImGui::SameLine();
    if (lever.axis < 0)
        return;                                            // detached: nothing more to show
    // Bound in X-Plane: [detach][warning][?], the fix next to the warning.
    if (bound) {
        if (ui::ui_square_icon_button_cai("##detachHere", ICON_FA_UNLINK, ImGui::GetFrameHeight())) {
            LOG_INFO("lever {} \"{}\" detached from axis {} (bound in X-Plane)", lever.id, lever.name, lever.axis);
            p.DetachLever_cai(lever.id);
            mCtx.profiles.MarkChanged_cai();
            mCtx.Say_cai("Detached: it keeps its mappings; move the right lever, then Give");
            mPicked = -1;
            Restart_cai();
            return;
        }
        ImGui::TimedTooltip::Text("%s", "Detach: take this axis away from the lever (it keeps its mappings).");
        ImGui::SameLine(0.0f, 2.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE);
        ImGui::SameLine(0.0f, 0.0f);
        ui::ui_help_marker_cai(kBoundHelp);
        ImGui::SameLine();
    }
    const std::vector<float>& values = mCtx.axes.Values_cai();
    const float raw = lever.axis < static_cast<int>(values.size()) ? values[static_cast<std::size_t>(lever.axis)] : 0.0f;
    const float cog = ImGui::GetFrameHeight();
    const float barW = std::max(ui::Px_cai(40.0f), ImGui::GetContentRegionAvail().x - cog - ImGui::GetStyle().ItemSpacing.x);
    ui::ui_bar_cai(raw, barW, ui::theme::kSaved, -1.0f, true);
    // Advanced: the dead zones, in a popup.
    ImGui::SameLine();
    if (ui::ui_square_icon_button_cai("##advanced", ICON_FA_COG, cog))
        mOpenAdvanced = true;
}

// The advanced settings of `lever` (the dead zones), in a popup inside the page.
void LeversPage::ui_advanced_cai(profile::Profile& p, const ImVec2& pagePos, const ImVec2& pageSize)
{
    constexpr const char* kPopup = "Advanced lever settings";
    profile::Lever* lever = mSelected.empty() ? nullptr : p.FindLever_cai(mSelected);
    if (mOpenAdvanced) {
        mOpenAdvanced = false;
        if (lever)
            ImGui::OpenPopup(kPopup);
    }
    const ImVec2 size(std::min(pageSize.x - 20.0f, ui::Px_cai(400.0f)), 0.0f);
    ImGui::SetNextWindowPos(ImVec2(pagePos.x + pageSize.x * 0.5f, pagePos.y + pageSize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    if (!ImGui::BeginPopupModal(kPopup, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize))
        return;
    if (!lever) {
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return;
    }
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted(lever->name.c_str());
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Dead zones: near each end of the travel the lever reads exactly 0 % (idle zone) or 100 % (end "
                           "zone), so it reaches both ends even when the hardware does not quite. The rest of the travel "
                           "is stretched between them. For everything this lever drives.");
    ImGui::Separator();
    // One slider per end, in whole percent (0..20).
    auto lmbda_zone = [&](const char* label, const char* id, float& zone) {
        int percent = static_cast<int>(zone * 100.0f + 0.5f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(ui::Px_cai(80.0f));
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderInt(id, &percent, 0, 20, "%d %%")) {
            zone = static_cast<float>(percent) / 100.0f;
            mCtx.profiles.MarkChanged_cai();
        }
    };
    lmbda_zone("Idle zone", "##idleZone", lever->idleZone);
    lmbda_zone("End zone", "##endZone", lever->endZone);
    // The live position, before and after the zones.
    const std::vector<float>& values = mCtx.axes.Values_cai();
    const float raw = lever->axis >= 0 && lever->axis < static_cast<int>(values.size()) ? values[static_cast<std::size_t>(lever->axis)] : 0.0f;
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Hardware");
    ImGui::SameLine(ui::Px_cai(80.0f));
    ui::ui_bar_cai(lever->reversed ? 1.0f - raw : raw, ImGui::GetContentRegionAvail().x, ui::theme::kButton, -1.0f, true);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Lever");
    ImGui::SameLine(ui::Px_cai(80.0f));
    ui::ui_bar_cai(levers::LeverPosition_cai(*lever, raw), ImGui::GetContentRegionAvail().x, ui::theme::kSaved, -1.0f, true);
    if (lever->axis < 0)
        ImGui::TextColored(ui::theme::kChangedText, "Detached: no live position.");
    ImGui::Separator();
    const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ui::ui_button_cai("Reset", ImVec2(half, 0))) {
        lever->idleZone = lever->endZone = info::kDefaultDeadZone;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("Close", ImVec2(half, 0)))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// The axes table: its header row stays in view, the rows scroll.
void LeversPage::ui_axes_cai(const profile::Profile& p, int best)
{
    const std::vector<float>& values = mCtx.axes.Values_cai();
    if (!mCtx.axes.Available_cai()) {
        ui::ui_wrapped_text_cai("X-Plane gives no joystick axes (sim/joystick/joystick_axis_values is missing).", &ui::theme::kErrorText);
        return;
    }
    const ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV |
                                  ImGuiTableFlags_Resizable;
    if (!ImGui::BeginTable("##axisTable", 4, flags, ImVec2(0.0f, 0.0f)))
        return;
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Axis");
    ImGui::TableSetupColumn("Is Bound?");
    ImGui::TableSetupColumn("Lever position", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("State");
    // The header row, one cell at a time, so each label gets its own explanation (hover, or click it).
    static const char* const kHeaderTips[] = {
        "X-Plane's number for this axis. All joystick devices are numbered together, in one list.",
        ("Does X-Plane's joystick settings assign this axis to something? The number is X-Plane's own code for what "
         "it drives. A lever used by Smart Levers must not be bound: orange when that matters."),
        "Where the axis is now, from 0 % to 100 %.",
        "Which lever uses this axis (green row), whether it is the picked one, or how far it moved while listening.",
    };
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
    for (int column = 0; column < 4; ++column) {
        if (!ImGui::TableSetColumnIndex(column))
            continue;
        ImGui::TableHeader(ImGui::TableGetColumnName(column));
        ImGui::TimedTooltip::TooltipConfig tip;      // longer text stays longer: about 8 s, plus time to read
        tip.max_display_cycles = std::max(504, 240 + static_cast<int>(std::strlen(kHeaderTips[column])) * 6);
        ImGui::TimedTooltip::Text(&tip, "%s", kHeaderTips[column]);
    }
    const ImU32 usedBg = ImGui::GetColorU32(ImVec4(ui::theme::kSaved.x, ui::theme::kSaved.y, ui::theme::kSaved.z, 0.30f));
    int shown = 0;
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const float value = values[static_cast<std::size_t>(i)];
        const int role = mCtx.axes.Assignment_cai(i);
        const float moved = mLearner.Moved_cai(i);
        const profile::Lever* usedBy = p.LeverOnAxis_cai(i);
        const bool known = mKnownAxes.count(i) > 0;
        if (!usedBy && !known && role <= 0 && std::fabs(value) < kNoise && moved < 0.01f)
            continue;                                         // not bound, resting at 0, never moved or used: not a lever
        if (usedBy || moved >= 0.01f || std::fabs(value) >= kNoise)
            mKnownAxes.insert(i);                             // stays in the table (e.g. after Detach, resting at 0)
        ++shown;
        ImGui::TableNextRow();
        if (usedBy)
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, usedBg);
        ImGui::PushID(i);
        ImGui::TableSetColumnIndex(0);
        ImGui::BeginDisabled(usedBy != nullptr);
        if (ImGui::Selectable(fmt::format("{}", i).c_str(), i == best && !usedBy, ImGuiSelectableFlags_SpanAllColumns))
            mPicked = i;
        ImGui::EndDisabled();
        ImGui::TableSetColumnIndex(1);
        // Bound matters only on a lever, or the axis about to become one: warn there; elsewhere just say it.
        const bool matters = usedBy || i == best;
        if (role > 0 && matters)
            ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE " bound (%d)", role);
        else if (role > 0)
            ImGui::TextDisabled("bound (%d)", role);
        else
            ImGui::TextDisabled("no");
        ImGui::TableSetColumnIndex(2);
        ui::ui_bar_cai(value, 0.0f, matters ? ui::theme::kSaved : ui::theme::kButton, -1.0f, true);
        ImGui::TableSetColumnIndex(3);
        if (usedBy)
            ImGui::TextUnformatted(usedBy->name.c_str());
        else if (i == best)
            ImGui::TextColored(ui::theme::kSavedText, "%s", ICON_FA_CHECK " picked");
        else if (moved >= 0.02f)
            ImGui::TextDisabled("moved %.0f %%", moved * 100.0f);
        ImGui::PopID();
    }
    if (shown == 0) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(2);
        ImGui::TextDisabled("No axis is bound or moving yet. Move a lever.");
    }
    ImGui::EndTable();
}

// Gives the axis to a new lever, or back to the picked detached one.
void LeversPage::AddLever_cai(profile::Profile& p, int axis)
{
    std::string name, from;
    if (profile::Lever* target = mSelected.empty() ? nullptr : p.FindLever_cai(mSelected)) {
        name = target->name;
        LOG_INFO("lever {} \"{}\" {} axis {} (X-Plane role {}); its mappings and events stay", target->id, name,
                 target->axis >= 0 ? fmt::format("moved from axis {} to", target->axis) : std::string("given"), axis,
                 mCtx.axes.Assignment_cai(axis));
        if (target->axis >= 0)
            from = fmt::format("axis {} > ", target->axis);
        target->axis = axis;
    } else {
        profile::Lever& lever = p.AddLever_cai(std::string(Utils::Trim_cai(mName)), axis);
        lever.reversed = mReversed;
        lever.idleZone = lever.endZone = info::kDefaultDeadZone;
        lever.mappings.push_back(profile::Mapping{});      // a throttle, no engines yet: picked in Mappings
        name = lever.name;
        LOG_INFO("lever {} \"{}\" added on axis {} (X-Plane role {})", lever.id, name, axis, mCtx.axes.Assignment_cai(axis));
        mReversed = false;                                 // "+ New lever" stays picked, for the next one
    }
    mCtx.profiles.MarkChanged_cai();
    if (mCtx.axes.Assignment_cai(axis) > 0)
        mCtx.Say_cai(fmt::format("{}: {}axis {} - but X-Plane still binds it: set it to none in X-Plane", name, from, axis), true);
    else
        mCtx.Say_cai(fmt::format("{}: {}axis {}. Move the next lever, or Done", name, from, axis));
    Restart_cai();
}

} // namespace sl::pages
