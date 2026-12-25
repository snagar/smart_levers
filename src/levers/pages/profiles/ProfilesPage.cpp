// smart_levers - step 1, Profiles: the named lever setups, and the one being updated

#include "levers/pages/profiles/ProfilesPage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"
#include "extensions/TimedTooltip/imgui_tooltip_ext.h"

#include "core/log/Log.h"
#include "levers/model/ProfileSet.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "core/util/Utils.h"

namespace sl::pages {

namespace {

constexpr const char* kPopupExit = "Unsaved changes";

// "2 levers - 2 on" for a profile.
std::string Summary_cai(const profile::Profile& p)
{
    if (p.levers.empty())
        return "no levers yet";
    int on = 0;
    for (const profile::Lever& lever : p.levers)
        for (const profile::Mapping& m : lever.mappings)
            on += m.enabled && !m.engines.empty() ? 1 : 0;
    return fmt::format("{} lever{} - {} on", p.levers.size(), p.levers.size() == 1 ? "" : "s", on);
}

} // namespace

ProfilesPage::ProfilesPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void ProfilesPage::ui_draw_cai()
{
    const auto& all = mCtx.profiles.All_cai();
    if (mCtx.updating && !mCtx.profiles.Active_cai())
        mCtx.updating = false;                              // the profile went away (deleted)
    if (mPicked < 0 || mPicked >= static_cast<int>(all.size()))
        mPicked = mCtx.profiles.ActiveIndex_cai() >= 0 ? mCtx.profiles.ActiveIndex_cai() : (all.empty() ? -1 : 0);
    if (mConfirmDelete && ImGui::GetTime() > mConfirmUntil)
        mConfirmDelete = false;                             // "Sure?" timed out
    const float leftW = std::max(ui::Px_cai(200.0f), ImGui::GetContentRegionAvail().x * 0.44f);
    ImGui::BeginChild("##profilesLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_list_cai();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##profilesRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ui_details_cai();
    ImGui::EndChild();
    ui_exit_popup_cai();
}

// The list, the name field, New / Duplicate and the Donate / About bar.
void ProfilesPage::ui_list_cai()
{
    const auto& all = mCtx.profiles.All_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("My profiles");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("A profile is a named lever setup. Any aircraft can use it.\n\n"
                           "Pick one to see it on the right. Activate (or a double-click) makes it the profile in use on "
                           "this aircraft; Release stops using it (the levers go back to X-Plane). Update also opens the "
                           "other steps to edit it; Exit update when you are done - the profile keeps running.\n\n"
                           ICON_FA_CHECK_CIRCLE " marks the profile in use. The aircraft it was used in are only noted, "
                           "as information. The profiles are .json files in the plugin's profiles folder.");
    const ImGuiStyle& style = ImGui::GetStyle();
    const float row = ImGui::GetFrameHeightWithSpacing();
    const float rows = 2.0f + (mNameMode == NameMode::None ? 0.0f : 1.0f);
    const float bottom = row * rows + style.ItemSpacing.y + 4.0f;
    ImGui::BeginChild("##profileList", ImVec2(0.0f, -bottom));
    if (all.empty())
        ui::ui_wrapped_text_cai("No profiles yet. Press New and give it a name, e.g. \"Concorde 2 levers\".", &ui::theme::kTextDim);
    const float pad = 3.0f;                                 // above and below the two lines, inside the highlight
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        const profile::Profile& p = all[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        const bool active = i == mCtx.profiles.ActiveIndex_cai();
        fonts::PushRole_cai(fonts::Role::Tree);
        const float nameH = ImGui::GetTextLineHeight();
        fonts::PopRole_cai();
        const float rowH = pad + nameH + ImGui::GetTextLineHeight() + pad;
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##pick", i == mPicked, ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick,
                              ImVec2(0.0f, rowH))) {
            mPicked = i;
            mConfirmDelete = false;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !mCtx.updating && !active)
                Activate_cai(i);                            // a shortcut for Activate
        }
        const bool hovered = ImGui::IsItemHovered();
        // The mark, centred on the name line.
        const float markH = ImGui::GetTextLineHeight();     // ui_state_mark_cai is a text line high
        ImGui::SetCursorPos(ImVec2(start.x, start.y + pad + (nameH - markH) * 0.5f));
        ui::ui_state_mark_cai(active);
        ImGui::SameLine();
        const float textX = ImGui::GetCursorPosX();
        ImGui::SetCursorPos(ImVec2(textX, start.y + pad));
        ImGui::BeginGroup();
        fonts::PushRole_cai(fonts::Role::Tree);
        const float textW = ImGui::GetContentRegionAvail().x;
        ui::ui_text_ellipsis_cai(fmt::format("{}{}", p.name, active && mCtx.profiles.Changed_cai() ? " *" : ""), textW);
        fonts::PopRole_cai();
        const std::string summary = Summary_cai(p);
        ui::ui_text_ellipsis_cai(summary, textW, &ui::theme::kTextDim);
        ImGui::EndGroup();
        if (hovered && ImGui::CalcTextSize(summary.c_str()).x > textW)
            ImGui::SetTooltip("%s", summary.c_str());       // cut: the whole text on hover
        ImGui::SetCursorPos(ImVec2(start.x, start.y + rowH + style.ItemSpacing.y));
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        ImGui::PopID();
    }
    for (const std::string& problem : mCtx.profiles.Problems_cai())
        ui::ui_wrapped_text_cai("Skipped: " + problem, &ui::theme::kErrorText);
    ImGui::EndChild();

    // The name field (New / Duplicate / Rename).
    if (mNameMode != NameMode::None) {
        if (mFocusName) {
            ImGui::SetKeyboardFocusHere();
            mFocusName = false;
        }
        const float okW = ImGui::CalcTextSize("OK").x + style.FramePadding.x * 2.0f;
        const float cancelW = ImGui::CalcTextSize(ICON_FA_TIMES).x + style.FramePadding.x * 2.0f;
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - okW - cancelW - style.ItemSpacing.x * 2.0f);
        const char* hint = mNameMode == NameMode::New ? "New profile name" : mNameMode == NameMode::Duplicate ? "Copy's name" : "New name";
        const bool enter = ImGui::InputTextWithHint("##name", hint, mName, sizeof(mName), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        const std::string name(Utils::Trim_cai(mName));
        const int except = mNameMode == NameMode::Rename ? mPicked : -1;
        const bool ok = !name.empty() && !mCtx.profiles.NameTaken_cai(name, except);
        if ((ui::ui_button_cai("OK", ImVec2(0, 0), ok) || (enter && ok)))
            ApplyName_cai();
        ImGui::SameLine();
        if (ui::ui_button_cai(ICON_FA_TIMES "##cancelName"))
            mNameMode = NameMode::None;
    }
    // New and Duplicate.
    const float w = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai(ICON_FA_PLUS " New", ImVec2(w, 0), !mCtx.updating || !mCtx.profiles.Changed_cai()))
        BeginName_cai(NameMode::New);
    ui::ui_tip_cai("A new, empty profile; it opens in update mode on this aircraft.");
    ImGui::SameLine();
    if (ui::ui_button_cai(ICON_FA_COPY " Duplicate", ImVec2(w, 0), mPicked >= 0))
        BeginName_cai(NameMode::Duplicate);
    ui::ui_tip_cai("A copy of the picked profile with its levers and mappings (not in update mode).");
    // Donate and About: always in view.
    ui::ui_donate_button_cai("profiles", ImVec2(0, 0), true);
    // ImGui::SameLine(); // saar
    // ImGui::AlignTextToFramePadding(); // saar
    // ImGui::TextDisabled("Free"); // saar
    const char* about = ICON_FA_INFO_CIRCLE " About";
    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(about).x - style.FramePadding.x * 2.0f);
    if (ui::ui_button_cai(about) && mOpenAbout)
        mOpenAbout();
}

// The picked profile: its name with Rename / Delete, Update or Exit update, what it holds.
void ProfilesPage::ui_details_cai()
{
    const profile::Aircraft& aircraft = mCtx.profiles.Aircraft_cai();
    if (mPicked < 0) {
        ui::ui_wrapped_text_cai("Make a profile on the left (New): it opens in update mode.", &ui::theme::kTextDim);
        return;
    }
    const profile::Profile& p = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)];
    const bool active = mPicked == mCtx.profiles.ActiveIndex_cai();
    const bool updatingThis = mCtx.updating && active;
    const profile::Profile* updated = mCtx.updating ? mCtx.profiles.Active_cai() : nullptr;
    profile::Profile* edit = updatingThis ? mCtx.profiles.Active_cai() : nullptr;   // only the profile being updated is edited
    // The name, then Rename and Delete.
    const float icon = ImGui::GetFrameHeight();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::AlignTextToFramePadding();
    ui::ui_text_ellipsis_cai(p.name, std::max(40.0f, ImGui::GetContentRegionAvail().x - (icon + 4.0f) * 2.0f));
    fonts::PopRole_cai();
    ImGui::SameLine(ImGui::GetContentRegionMax().x - icon * 2.0f - 4.0f);
    if (ui::ui_square_icon_button_cai("##rename", ICON_FA_PEN, icon))
        BeginName_cai(NameMode::Rename);
    ui::ui_tip_cai("Rename this profile (the name field opens under the list).");
    ImGui::SameLine(0.0f, 4.0f);
    const bool canDelete = !updatingThis;
    if (ui::ui_square_icon_button_cai("##delete", mConfirmDelete ? ICON_FA_CHECK : ICON_FA_TRASH, icon, canDelete,
                                      mConfirmDelete ? ui::theme::kError : ui::theme::kButtonOff)) {
        if (!mConfirmDelete) {
            mConfirmDelete = true;
            mConfirmUntil = ImGui::GetTime() + 3.0;
        } else {
            std::string error;
            const std::string name = p.name;
            if (mCtx.profiles.Delete_cai(mPicked, error))
                mCtx.Say_cai(fmt::format("Deleted \"{}\"", name));
            else
                mCtx.Say_cai(error, true);
            mPicked = -1;
            mConfirmDelete = false;
            return;
        }
    }
    ui::ui_tip_cai(!canDelete ? "Exit update first to delete this profile."
                                    : mConfirmDelete ? "Click again to delete it, with its file."
                                                     : "Delete this profile (click twice).");
    // Update / Exit update.
    const float full = ImGui::GetContentRegionAvail().x;
    if (updatingThis) {
        const char* next = p.AttachedLevers_cai() == 0 ? "Levers >" : "Mappings >";
        const float nextW = ImGui::CalcTextSize(next).x + ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f;
        if (ui::ui_color_button_cai(ICON_FA_TIMES " Exit update", ImVec2(full - nextW - ImGui::GetStyle().ItemSpacing.x, 0),
                                    ui::theme::kChanged))
            RequestExit_cai();
        ImGui::SameLine();
        if (ui::ui_color_button_cai(next, ImVec2(nextW, 0), ui::theme::kButton))
            mCtx.show(p.AttachedLevers_cai() == 0 ? Page::Levers : Page::Mappings);
    } else if (updated) {
        ui::ui_color_button_cai(fmt::format("Exit update on \"{}\" first", updated->name).c_str(), ImVec2(full, 0),
                                ui::theme::kButton, false);
    } else {
        // Not updating: Activate (or Release, when it is in use) beside Update.
        const bool hasAircraft = !aircraft.acf.empty();
        const float half = (full - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (active) {
            if (ui::ui_color_button_cai(ICON_FA_STOP " Release", ImVec2(half, 0), ui::theme::kButton)) {
                const std::string name = p.name;
                mCtx.profiles.Release_cai();
                mCtx.Say_cai(fmt::format("\"{}\" released: no profile in use, the levers are X-Plane's", name));
                return;
            }
            ui::ui_tip_cai("No profile drives the levers any more: everything goes back to X-Plane. Activate "
                                            "a profile to use one again.");
        } else {
            if (ui::ui_color_button_cai(ICON_FA_PLAY " Activate", ImVec2(half, 0), ui::theme::kSaved, hasAircraft))
                Activate_cai(mPicked);
            ui::ui_tip_cai(hasAircraft ? "Make this the profile in use on this aircraft, without editing it "
                                                          "(double-click it in the list does the same)."
                                                        : "Load an aircraft first.");
        }
        ImGui::SameLine();
        if (ui::ui_color_button_cai(ICON_FA_PEN " Update", ImVec2(half, 0), ui::theme::kSaved, hasAircraft))
            StartUpdate_cai(mPicked);
        ui::ui_tip_cai(hasAircraft ? "Make this the profile in use on this aircraft and open Levers, Mappings, "
                                                      "Check live and Events to edit it."
                                                    : "Load an aircraft first.");
    }
    // Where it is used.
    ImGui::TextDisabled("This aircraft:");
    ImGui::SameLine();
    ImGui::TextUnformatted(aircraft.name.empty() ? "-" : fmt::format("{} ({} engines)", aircraft.name, aircraft.engines).c_str());
    ImGui::TextDisabled("Used in:");
    ImGui::SameLine();
    if (p.usedIn.empty())
        ImGui::TextDisabled("not yet");
    ImGui::BeginGroup();
    for (std::size_t i = 0; i < p.usedIn.size() && i < 3; ++i)
        ImGui::TextUnformatted(fmt::format("{} - {}", p.usedIn[i].aircraft, p.usedIn[i].last).c_str());
    ImGui::EndGroup();
    if (active && !mCtx.updating)
        ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK " In use%s", mCtx.profiles.Confirmed_cai() ? "" : " (waits for Update on this aircraft)");
    ImGui::Separator();

    // The mappings, a switch each (only while updating this profile).
    const float allH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##mappings", ImVec2(0.0f, -allH));
    bool changed = false;
    if (p.levers.empty())
        ui::ui_wrapped_text_cai(updatingThis ? "No levers yet: step 2, Levers." : "No levers yet.", &ui::theme::kTextDim);
    // Sorted by layer, then lever (a thin "Layer N" line between the layers).
    for (int layer = 1; layer <= std::max(1, p.layers); ++layer) {
        if (p.layers > 1) {
            ImGui::TextDisabled("Layer %d", layer);
            ImGui::Separator();
        }
        for (std::size_t l = 0; l < p.levers.size(); ++l) {
            const profile::Lever& lever = p.levers[l];
            for (std::size_t m = 0; m < lever.mappings.size(); ++m) {
                if (lever.mappings[m].layer != layer)
                    continue;
                const profile::Mapping& mapping = lever.mappings[m];
                bool on = mapping.enabled;
                ImGui::PushID(static_cast<int>(l * 100 + m));
                if (ui::ui_switch_cai("##on", on, edit != nullptr) && edit) {
                    edit->levers[l].mappings[m].enabled = on;
                    changed = true;
                }
                ImGui::SameLine();
                ImGui::AlignTextToFramePadding();
                std::string engines;
                for (int e : mapping.engines)
                    engines += fmt::format("{} ", e);
                const std::string text = fmt::format("{} > {} {}", lever.name, profile::KindName_cai(mapping.kind),
                                                     engines.empty() ? std::string("(no engines)") : engines);
                if (on)
                    ImGui::TextUnformatted(text.c_str());
                else
                    ImGui::TextDisabled("%s", text.c_str());
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();
    if (changed) {
        mCtx.profiles.MarkChanged_cai();
        mCtx.Say_cai("Changed: it works now; Save on step 3 (Mappings), or when you exit update");
    }
    const float half = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai("All on", ImVec2(half, 0), edit && !p.levers.empty())) {
        edit->SetAllMappings_cai(true);
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("All off", ImVec2(half, 0), edit && !p.levers.empty())) {
        edit->SetAllMappings_cai(false);
        mCtx.profiles.MarkChanged_cai();
    }
}

// Profile `index` becomes the profile in use on this aircraft (no editing).
bool ProfilesPage::Activate_cai(int index)
{
    std::string error;
    const std::string name = mCtx.profiles.All_cai()[static_cast<std::size_t>(index)].name;
    if (!mCtx.profiles.Use_cai(index, Utils::Today_cai(), error)) {
        mCtx.Say_cai(error, true);
        return false;
    }
    mPicked = mCtx.profiles.ActiveIndex_cai();
    LOG_INFO("profile \"{}\" activated", name);
    mCtx.Say_cai(fmt::format("\"{}\" in use on {}", name, mCtx.profiles.Aircraft_cai().name));
    return true;
}

// Update mode on profile `index`: it becomes the profile in use on this aircraft.
void ProfilesPage::StartUpdate_cai(int index)
{
    std::string error;
    const std::string name = mCtx.profiles.All_cai()[static_cast<std::size_t>(index)].name;
    if (!mCtx.profiles.Use_cai(index, Utils::Today_cai(), error)) {
        mCtx.Say_cai(error, true);
        return;
    }
    mCtx.updating = true;
    mPicked = mCtx.profiles.ActiveIndex_cai();
    LOG_INFO("updating profile \"{}\"", name);
    mCtx.Say_cai(fmt::format("Updating \"{}\" on {}", name, mCtx.profiles.Aircraft_cai().name));
}

// Exit update: at once, or after Save / Discard when there are changes.
void ProfilesPage::RequestExit_cai()
{
    if (mCtx.profiles.Changed_cai()) {
        mOpenExit = true;
        return;
    }
    FinishExit_cai();
}

// Leaves update mode (the profile keeps running).
void ProfilesPage::FinishExit_cai()
{
    mCtx.updating = false;
    if (const profile::Profile* p = mCtx.profiles.Active_cai())
        mCtx.Say_cai(fmt::format("Done updating \"{}\": it keeps running", p->name));
}

// The "Unsaved changes" popup: Save / Discard / Cancel.
void ProfilesPage::ui_exit_popup_cai()
{
    if (mOpenExit) {
        ImGui::OpenPopup(kPopupExit);
        mOpenExit = false;
    }
    const ImVec2 winPos = ImGui::GetWindowPos(), winSize = ImGui::GetWindowSize();
    ImGui::SetNextWindowPos(ImVec2(winPos.x + winSize.x * 0.5f, winPos.y + winSize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(std::min(winSize.x - 20.0f, ui::Px_cai(380.0f)), 0.0f), ImGuiCond_Always);
    if (!ImGui::BeginPopupModal(kPopupExit, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize))
        return;
    const profile::Profile* p = mCtx.profiles.Active_cai();
    ui::ui_wrapped_text_cai(fmt::format("\"{}\" has changes that are not saved. Save them before you exit update?",
                                        p ? p->name : std::string()));
    ImGui::Spacing();
    const float third = ui::ui_fill_width_cai(3);
    std::string error;
    if (ui::ui_color_button_cai("Save", ImVec2(third, 0), ui::theme::kSaved)) {
        if (mCtx.profiles.SaveActive_cai(error)) {
            FinishExit_cai();
            ImGui::CloseCurrentPopup();
        } else {
            mCtx.Say_cai(error, true);
        }
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai("Discard", ImVec2(third, 0), ui::theme::kError)) {
        if (mCtx.profiles.RevertActive_cai(error)) {
            FinishExit_cai();
            ImGui::CloseCurrentPopup();
        } else {
            mCtx.Say_cai(error, true);
        }
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("Cancel", ImVec2(third, 0)))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// Starts typing a name.
void ProfilesPage::BeginName_cai(NameMode mode)
{
    mNameMode = mode;
    mFocusName = true;
    mConfirmDelete = false;
    std::string start;
    if (mode == NameMode::Duplicate && mPicked >= 0)
        start = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)].name + " copy";
    else if (mode == NameMode::Rename && mPicked >= 0)
        start = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)].name;
    std::snprintf(mName, sizeof(mName), "%s", start.c_str());
}

// Does what the name field was opened for.
void ProfilesPage::ApplyName_cai()
{
    const std::string name(Utils::Trim_cai(mName));
    std::string error;
    int index = -1;
    if (mNameMode == NameMode::New)
        index = mCtx.profiles.New_cai(name, error);
    else if (mNameMode == NameMode::Duplicate)
        index = mCtx.profiles.Duplicate_cai(mPicked, name, error);
    else if (mNameMode == NameMode::Rename && mCtx.profiles.Rename_cai(mPicked, name, error))
        index = mPicked;
    if (index < 0 && mNameMode != NameMode::Rename) {
        mCtx.Say_cai(error, true);
        return;
    }
    if (!error.empty()) {
        mCtx.Say_cai(error, true);
        return;
    }
    if (mNameMode == NameMode::Rename) {
        // Sorting may have moved it: find it by name.
        const auto& all = mCtx.profiles.All_cai();
        for (std::size_t i = 0; i < all.size(); ++i)
            if (all[i].name == name)
                index = static_cast<int>(i);
    }
    const NameMode mode = mNameMode;
    mPicked = index;
    mNameMode = NameMode::None;
    mCtx.Say_cai(fmt::format("Saved \"{}\"", name));
    if (mode == NameMode::New && !mCtx.updating && !mCtx.profiles.Aircraft_cai().acf.empty())
        StartUpdate_cai(index);                            // a new profile opens in update mode
}

} // namespace sl::pages
