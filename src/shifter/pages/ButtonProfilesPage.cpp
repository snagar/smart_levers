// smart_levers - Button Shifter step 1, Button profile: the named button setups, and the one in use

#include "shifter/pages/ButtonProfilesPage.h"

#include <algorithm>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "core/log/Log.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "core/util/Utils.h"
#include "levers/model/ProfileSet.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/model/ButtonProfileSet.h"

namespace sl::shifter {

namespace {

// "3 sets - 12 slots".
std::string Summary_cai(const ButtonProfile& p)
{
    const int used = p.UsedSlots_cai();
    return fmt::format("{} set{} - {} slot{} used", p.sets.size(), p.sets.size() == 1 ? "" : "s", used, used == 1 ? "" : "s");
}

// Slots with an action in `set`.
int UsedIn_cai(const ButtonSet& set)
{
    return static_cast<int>(std::count_if(set.slots.begin(), set.slots.end(), [](const Action& a) { return a.kind != ActionKind::None; }));
}

} // namespace

ButtonProfilesPage::ButtonProfilesPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void ButtonProfilesPage::ui_draw_cai()
{
    const auto& all = mCtx.buttons.All_cai();
    if (mPicked < 0 || mPicked >= static_cast<int>(all.size()))
        mPicked = mCtx.buttons.ActiveIndex_cai() >= 0 ? mCtx.buttons.ActiveIndex_cai() : (all.empty() ? -1 : 0);
    if (mConfirmDelete && ImGui::GetTime() > mConfirmUntil)
        mConfirmDelete = false;
    const bool saveBar = mCtx.buttons.Changed_cai();
    const float bottom = saveBar ? ImGui::GetFrameHeightWithSpacing() + 2.0f : 0.0f;
    const float leftW = std::max(ui::Px_cai(200.0f), ImGui::GetContentRegionAvail().x * 0.44f);
    ImGui::BeginChild("##buttonProfilesLeft", ImVec2(leftW, -bottom), ImGuiChildFlags_Borders);
    ui_list_cai();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##buttonProfilesRight", ImVec2(0.0f, -bottom), ImGuiChildFlags_Borders);
    ui_details_cai();
    ImGui::EndChild();
    if (saveBar)
        ui_save_bar_cai();
}

// The list, the name field, New / Duplicate.
void ButtonProfilesPage::ui_list_cai()
{
    const auto& all = mCtx.buttons.All_cai();
    const std::string acf = mCtx.profiles.Aircraft_cai().acf;
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Button profiles");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("A button profile gives your hardware buttons their jobs, in sets: the same button can turn the "
                           "heading in one set and the altitude in another.\n\n"
                           "Bind your buttons once, in X-Plane's joystick settings, to smart_levers/button/01 .. 16, and "
                           "one button to smart_levers/set/next (or set_1 .. 20, hold_1 .. 20) to change the set.\n\n"
                           "One button profile is in use at a time (" ICON_FA_CHECK_CIRCLE "). It is not tied to an "
                           "aircraft, but it can be picked by itself: for this aircraft, or as the default for aircraft "
                           "with none of their own. The files are in the plugin's profiles/buttons folder.");
    const ImGuiStyle& style = ImGui::GetStyle();
    const float row = ImGui::GetFrameHeightWithSpacing();
    const float rows = 1.0f + (mNameMode == NameMode::None ? 0.0f : 1.0f);
    ImGui::BeginChild("##buttonProfileList", ImVec2(0.0f, -(row * rows + style.ItemSpacing.y + 4.0f)));
    if (all.empty())
        ui::ui_wrapped_text_cai("No button profiles yet. Press New and give it a name, e.g. \"PC-12 autopilot\".", &ui::theme::kTextDim);
    const float pad = 3.0f;
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        const ButtonProfile& p = all[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        const bool active = i == mCtx.buttons.ActiveIndex_cai();
        fonts::PushRole_cai(fonts::Role::Tree);
        const float nameH = ImGui::GetTextLineHeight();
        fonts::PopRole_cai();
        const float rowH = pad + nameH + ImGui::GetTextLineHeight() + pad;
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##pick", i == mPicked, ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick,
                              ImVec2(0.0f, rowH))) {
            mPicked = i;
            mConfirmDelete = false;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !active)
                Activate_cai(i);                            // a shortcut for Activate
        }
        ImGui::SetCursorPos(ImVec2(start.x, start.y + pad + (nameH - ImGui::GetTextLineHeight()) * 0.5f));
        ui::ui_state_mark_cai(active);
        ImGui::SameLine();
        const float textX = ImGui::GetCursorPosX();
        ImGui::SetCursorPos(ImVec2(textX, start.y + pad));
        ImGui::BeginGroup();
        fonts::PushRole_cai(fonts::Role::Tree);
        const float textW = ImGui::GetContentRegionAvail().x;
        ui::ui_text_ellipsis_cai(fmt::format("{}{}", p.name, active && mCtx.buttons.Changed_cai() ? " *" : ""), textW);
        fonts::PopRole_cai();
        std::string tags;
        if (mCtx.buttons.IsDefault_cai(i))
            tags += " - default";
        if (!acf.empty() && mCtx.buttons.UsedForAircraft_cai(i, acf))
            tags += " - this aircraft";
        ui::ui_text_ellipsis_cai(Summary_cai(p) + tags, textW, &ui::theme::kTextDim);
        ImGui::EndGroup();
        ImGui::SetCursorPos(ImVec2(start.x, start.y + rowH + style.ItemSpacing.y));
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        ImGui::PopID();
    }
    for (const std::string& problem : mCtx.buttons.Problems_cai())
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
        const bool ok = !name.empty() && !mCtx.buttons.NameTaken_cai(name, mNameMode == NameMode::Rename ? mPicked : -1);
        if (ui::ui_button_cai("OK", ImVec2(0, 0), ok) || (enter && ok))
            ApplyName_cai();
        ImGui::SameLine();
        if (ui::ui_button_cai(ICON_FA_TIMES "##cancelName"))
            mNameMode = NameMode::None;
    }
    const float w = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai(ICON_FA_PLUS " New", ImVec2(w, 0)))
        BeginName_cai(NameMode::New);
    ui::ui_tip_cai("A new button profile with one empty set; it becomes the one in use.");
    ImGui::SameLine();
    if (ui::ui_button_cai(ICON_FA_COPY " Duplicate", ImVec2(w, 0), mPicked >= 0))
        BeginName_cai(NameMode::Duplicate);
    ui::ui_tip_cai("A copy of the picked profile with all its sets.");
}

// The picked profile.
void ButtonProfilesPage::ui_details_cai()
{
    if (mPicked < 0) {
        ui::ui_wrapped_text_cai("Make a button profile on the left (New).", &ui::theme::kTextDim);
        return;
    }
    const ButtonProfile& p = mCtx.buttons.All_cai()[static_cast<std::size_t>(mPicked)];
    const bool active = mPicked == mCtx.buttons.ActiveIndex_cai();
    const profile::Aircraft& aircraft = mCtx.profiles.Aircraft_cai();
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
    if (ui::ui_square_icon_button_cai("##delete", mConfirmDelete ? ICON_FA_CHECK : ICON_FA_TRASH, icon, true,
                                      mConfirmDelete ? ui::theme::kError : ui::theme::kButtonOff)) {
        if (!mConfirmDelete) {
            mConfirmDelete = true;
            mConfirmUntil = ImGui::GetTime() + 3.0;
        } else {
            std::string error;
            const std::string name = p.name;
            if (mCtx.buttons.Delete_cai(mPicked, error))
                mCtx.Say_cai(fmt::format("Deleted \"{}\"", name));
            else
                mCtx.Say_cai(error, true);
            mPicked = -1;
            mConfirmDelete = false;
            return;
        }
    }
    ui::ui_tip_cai(mConfirmDelete ? "Click again to delete it, with its file." : "Delete this button profile (click twice).");

    // Activate or Release, and Sets >.
    const float half = ui::ui_fill_width_cai(2);
    if (active) {
        if (ui::ui_color_button_cai(ICON_FA_STOP " Release", ImVec2(half, 0), ui::theme::kButton)) {
            const std::string name = p.name;
            if (mCtx.buttons.Changed_cai()) {
                std::string error;
                if (!mCtx.buttons.SaveActive_cai(error)) {
                    mCtx.Say_cai(error, true);
                    return;
                }
            }
            mCtx.buttons.Release_cai();
            mCtx.Say_cai(fmt::format("\"{}\" released: the slot commands do nothing now", name));
            return;
        }
        ui::ui_tip_cai("No button profile in use: the slot commands do nothing (changes are saved first).");
    } else {
        if (ui::ui_color_button_cai(ICON_FA_PLAY " Activate", ImVec2(half, 0), ui::theme::kSaved))
            Activate_cai(mPicked);
        ui::ui_tip_cai("Make this the button profile in use (a double-click in the list does the same). Changes to the "
                       "one in use before are saved first.");
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai("Sets >", ImVec2(half, 0), ui::theme::kButton, active))
        mCtx.show(Page::ButtonSets);
    ui::ui_tip_cai(active ? "Step 2: the sets and what each slot does." : "Activate it first: the sets of the profile in use are edited.");

    // Picked by itself: for this aircraft, or as the default.
    ImGui::Spacing();
    const bool hasAircraft = !aircraft.acf.empty();
    bool forAircraft = hasAircraft && mCtx.buttons.UsedForAircraft_cai(mPicked, aircraft.acf);
    if (ui::ui_switch_cai("##forAircraft", forAircraft, hasAircraft)) {
        mCtx.buttons.UseForAircraft_cai(mPicked, aircraft.acf, forAircraft);
        mCtx.Say_cai(forAircraft ? fmt::format("\"{}\" is used whenever {} is loaded", p.name, aircraft.name)
                                 : fmt::format("{} has no button profile of its own now", aircraft.name));
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ui::ui_text_ellipsis_cai(hasAircraft ? fmt::format("For this aircraft: {}", aircraft.name) : std::string("For this aircraft (none loaded)"),
                             std::max(40.0f, ImGui::GetContentRegionAvail().x - ImGui::GetFontSize() * 1.5f));
    ImGui::SameLine();
    ui::ui_help_marker_cai("On: whenever this aircraft is loaded, this button profile is put in use by itself. Another "
                           "aircraft can use the same profile. Off: the aircraft takes the default (if there is one).");
    bool isDefault = mCtx.buttons.IsDefault_cai(mPicked);
    if (ui::ui_switch_cai("##default", isDefault)) {
        mCtx.buttons.SetDefault_cai(isDefault ? mPicked : -1);
        mCtx.Say_cai(isDefault ? fmt::format("\"{}\" is the default button profile", p.name) : std::string("No default button profile"));
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Default for other aircraft");
    ImGui::SameLine();
    ui::ui_help_marker_cai("On: an aircraft with no button profile of its own takes this one when it is loaded. One "
                           "profile at most is the default. With none, the profile in use stays.");
    if (active)
        ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK " In use - set %d of %zu", mCtx.buttonRunner.Set_cai(), p.sets.size());
    ImGui::Separator();

    // Its sets.
    ImGui::BeginChild("##sets", ImVec2(0.0f, 0.0f));
    for (std::size_t i = 0; i < p.sets.size(); ++i) {
        const ButtonSet& set = p.sets[i];
        const bool inUse = active && static_cast<int>(i) + 1 == mCtx.buttonRunner.Set_cai();
        ImGui::TextUnformatted(fmt::format("{}{:>2}", inUse ? ICON_FA_CARET_RIGHT " " : "  ", i + 1).c_str());
        ImGui::SameLine();
        ImGui::TextUnformatted(set.name.c_str());
        ImGui::SameLine();
        const int used = UsedIn_cai(set);
        ImGui::TextDisabled("- %d slot%s", used, used == 1 ? "" : "s");
    }
    ImGui::EndChild();
}

// Save / Revert of the profile in use.
void ButtonProfilesPage::ui_save_bar_cai()
{
    const ButtonProfile* p = mCtx.buttons.Active_cai();
    const float half = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai("Revert", ImVec2(half, 0))) {
        std::string error;
        if (mCtx.buttons.RevertActive_cai(error))
            mCtx.Say_cai("Changes dropped");
        else
            mCtx.Say_cai(error, true);
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai(fmt::format("Save \"{}\"", p ? p->name : std::string()).c_str(), ImVec2(half, 0), ui::theme::kChanged)) {
        std::string error;
        if (mCtx.buttons.SaveActive_cai(error))
            mCtx.Say_cai("Saved");
        else
            mCtx.Say_cai(error, true);
    }
}

// Profile `index` in use now.
bool ButtonProfilesPage::Activate_cai(int index)
{
    std::string error;
    if (!mCtx.buttons.Activate_cai(index, error)) {
        mCtx.Say_cai(error, true);
        return false;
    }
    mPicked = index;
    mCtx.Say_cai(fmt::format("\"{}\" in use", mCtx.buttons.All_cai()[static_cast<std::size_t>(index)].name));
    return true;
}

// Starts typing a name.
void ButtonProfilesPage::BeginName_cai(NameMode mode)
{
    mNameMode = mode;
    mFocusName = true;
    mConfirmDelete = false;
    std::string start;
    if (mode == NameMode::Duplicate && mPicked >= 0)
        start = mCtx.buttons.All_cai()[static_cast<std::size_t>(mPicked)].name + " copy";
    else if (mode == NameMode::Rename && mPicked >= 0)
        start = mCtx.buttons.All_cai()[static_cast<std::size_t>(mPicked)].name;
    std::snprintf(mName, sizeof(mName), "%s", start.c_str());
}

// Does what the name field was opened for.
void ButtonProfilesPage::ApplyName_cai()
{
    const std::string name(Utils::Trim_cai(mName));
    std::string error;
    int index = -1;
    if (mNameMode == NameMode::New)
        index = mCtx.buttons.New_cai(name, error);
    else if (mNameMode == NameMode::Duplicate)
        index = mCtx.buttons.Duplicate_cai(mPicked, name, error);
    else if (mNameMode == NameMode::Rename && mCtx.buttons.Rename_cai(mPicked, name, error))
        index = mPicked;
    if (index < 0 || !error.empty()) {
        mCtx.Say_cai(error.empty() ? std::string("not done") : error, true);
        return;
    }
    const NameMode mode = mNameMode;
    mNameMode = NameMode::None;
    mPicked = index;
    LOG_INFO("button profile \"{}\" {}", name, mode == NameMode::New ? "made" : mode == NameMode::Duplicate ? "copied" : "renamed");
    if (mode == NameMode::New && Activate_cai(index))
        mCtx.Say_cai(fmt::format("\"{}\" made and in use: give its slots their jobs on step 2, Sets", name));
    else if (mode != NameMode::New)
        mCtx.Say_cai(fmt::format("Saved \"{}\"", name));
}

} // namespace sl::shifter
