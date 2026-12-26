// smart_levers - Button Shifter step 2, Sets: the sets of the profile in use, and what each slot does

#include "shifter/pages/ButtonSetsPage.h"

#include <algorithm>
#include <cstdio>
#include <vector>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "core/commands/NameFinder.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "core/util/Utils.h"
#include "core/aircraft/Cockpit.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/engine/ControlFill.h"
#include "shifter/model/ButtonProfileSet.h"

namespace sl::shifter {

namespace {

// Slots with an action in `set`.
int UsedIn_cai(const ButtonSet& set)
{
    return static_cast<int>(std::count_if(set.slots.begin(), set.slots.end(), [](const Action& a) { return a.kind != ActionKind::None; }));
}

// The chip colour of a slot: command, dataref, nothing.
const ImVec4& KindColor_cai(ActionKind kind)
{
    return kind == ActionKind::Command ? ui::theme::kCatCommand : kind == ActionKind::Dataref ? ui::theme::kCatDataref : ui::theme::kCatNotUsed;
}

// The width of the widest field label ("Command"), so every field starts at the same x.
float LabelWidth_cai()
{
    float w = 0.0f;
    for (const char* label : {"Command", "Dataref", "Element", "Values", "Let go"})
        w = std::max(w, ImGui::CalcTextSize(label).x);
    return w;
}

// A label, then the field on the same line at `x`.
void ui_label_cai(const char* label, float x)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(x);
}

} // namespace

ButtonSetsPage::ButtonSetsPage(PageContext& context)
    : mCtx(context),
      mCommands(events::LookupKind::Command, context.settings, context.cockpit),
      mDatarefs(events::LookupKind::Dataref, context.settings, context.cockpit)
{
}

// Opens a slot in the editor.
void ButtonSetsPage::OpenSlot_cai(int setIndex, int slot)
{
    mSet = std::max(0, setIndex);
    mSlot = std::clamp(slot, 0, kSlots);
    CloseFinders_cai();
    mBufferFor = -1;
}

// Draws the page.
void ButtonSetsPage::ui_draw_cai()
{
    ButtonProfile* p = mCtx.buttons.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a button profile and press Activate (step 1).", &ui::theme::kChangedText);
        return;
    }
    if (mProfileSeen != p || mCtx.buttons.ActiveIndex_cai() != mProfileIndex) {
        mProfileSeen = p;
        mProfileIndex = mCtx.buttons.ActiveIndex_cai();
        OpenSlot_cai(0, 0);
    }
    if (p->sets.empty()) {
        p->EnsureOneSet_cai();
        Changed_cai();
    }
    if (mSet >= static_cast<int>(p->sets.size())) {
        mSet = static_cast<int>(p->sets.size()) - 1;
        mSlot = 0;
    }
    if (mConfirmDelete && ImGui::GetTime() > mConfirmUntil)
        mConfirmDelete = false;
    ui::ui_profile_line_cai(p->name, "Each set gives the 16 slot buttons their jobs; the set in use decides.");
    const float saveH = ImGui::GetFrameHeightWithSpacing() + 2.0f;
    // The finder: over the page's full width until a name is picked or it is closed.
    ui::NameFinder* finder = mCommands.IsOpen_cai() ? &mCommands : mDatarefs.IsOpen_cai() ? &mDatarefs : nullptr;
    if (finder && mSlot < 1)
        CloseFinders_cai();
    else if (finder) {
        ui::NameFinder::Pick pick;
        if (finder->ui_draw_cai(pick, -saveH))
            ApplyPick_cai(p->sets[static_cast<std::size_t>(mSet)].slots[static_cast<std::size_t>(mSlot - 1)], pick);
        ui_save_bar_cai();
        return;
    }
    const float leftW = std::max(ui::Px_cai(150.0f), ImGui::GetContentRegionAvail().x * 0.28f);
    ImGui::BeginChild("##setsLeft", ImVec2(leftW, -saveH), ImGuiChildFlags_Borders);
    ui_sets_cai(*p);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##setsRight", ImVec2(0.0f, -saveH), ImGuiChildFlags_Borders);
    if (ui_set_title_cai(*p)) {
        ButtonSet& set = p->sets[static_cast<std::size_t>(mSet)];
        if (mSlot >= 1)
            ui_editor_cai(set, set.slots[static_cast<std::size_t>(mSlot - 1)]);
        else
            ui_slots_cai(set);
    }
    ImGui::EndChild();
    ui_save_bar_cai();
}

// The sets, + New set and Copy.
void ButtonSetsPage::ui_sets_cai(ButtonProfile& p)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Sets");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("A set gives each of the 16 slots a job. Your buttons stay bound to the same slots; changing "
                           "the set changes what they do - e.g. one set for the heading, one for the altitude.\n\n"
                           ICON_FA_CHECK_CIRCLE " marks the set in use. Double-click a set to put it in use now.\n\n"
                           "In X-Plane, bind a button to smart_levers/set/next (or previous), or straight to "
                           "smart_levers/set/set_N, or hold_N (that set while the button is held). Up to 20 sets.");
    const float row = ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("##setList", ImVec2(0.0f, -(row + 4.0f)));
    const int inUse = mCtx.buttonRunner.Set_cai();
    const int count = static_cast<int>(p.sets.size());
    for (int i = 0; i < count; ++i) {
        const ButtonSet& set = p.sets[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        const ImVec2 start = ImGui::GetCursorPos();
        const float rowH = ImGui::GetTextLineHeight() * 2.0f + 4.0f;
        if (ImGui::Selectable("##set", i == mSet, ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick, ImVec2(0.0f, rowH))) {
            if (i != mSet) {
                mSet = i;
                mSlot = 0;
                CloseFinders_cai();
                mConfirmDelete = false;
            }
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                mCtx.buttonRunner.Shift_cai().Set_cai(i + 1, count);
                mCtx.Say_cai(fmt::format("Set {} \"{}\" in use", i + 1, set.name));
            }
        }
        ImGui::SetCursorPos(ImVec2(start.x, start.y + 2.0f));
        ui::ui_state_mark_cai(i + 1 == inUse);
        ImGui::SameLine();
        ImGui::BeginGroup();
        const float textW = ImGui::GetContentRegionAvail().x;
        ui::ui_text_ellipsis_cai(fmt::format("{} {}", i + 1, set.name), textW);
        const int used = UsedIn_cai(set);
        ui::ui_text_ellipsis_cai(fmt::format("{} slot{}", used, used == 1 ? "" : "s"), textW, &ui::theme::kTextDim);
        ImGui::EndGroup();
        ImGui::SetCursorPos(ImVec2(start.x, start.y + rowH + ImGui::GetStyle().ItemSpacing.y));
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        ImGui::PopID();
    }
    ImGui::EndChild();
    const bool room = count < kMaxSets;
    const float w = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai(ICON_FA_PLUS " New", ImVec2(w, 0), room)) {
        ButtonSet set;
        set.name = fmt::format("Set {}", count + 1);
        p.sets.push_back(std::move(set));
        mSet = count;
        mSlot = 0;
        Changed_cai();
    }
    ui::ui_tip_cai(room ? "A new, empty set at the end." : "20 sets is the most.");
    ImGui::SameLine();
    if (ui::ui_button_cai(ICON_FA_COPY " Copy", ImVec2(w, 0), room)) {
        ButtonSet copy = p.sets[static_cast<std::size_t>(mSet)];
        copy.name += " copy";
        p.sets.insert(p.sets.begin() + mSet + 1, std::move(copy));
        ++mSet;
        mSlot = 0;
        mCtx.buttonRunner.ResetCycles_cai();
        Changed_cai();
    }
    ui::ui_tip_cai(room ? "A copy of the picked set with all its slots, right after it." : "20 sets is the most.");
}

// The picked set's title line. False when it was deleted.
bool ButtonSetsPage::ui_set_title_cai(ButtonProfile& p)
{
    ButtonSet& set = p.sets[static_cast<std::size_t>(mSet)];
    const int count = static_cast<int>(p.sets.size());
    const float icon = ImGui::GetFrameHeight();
    ImGui::AlignTextToFramePadding();
    fonts::PushRole_cai(fonts::Role::Bold);
    ImGui::Text("Set %d", mSet + 1);
    fonts::PopRole_cai();
    ImGui::SameLine();
    char name[32];
    std::snprintf(name, sizeof(name), "%s", set.name.c_str());
    ImGui::SetNextItemWidth(std::max(ui::Px_cai(60.0f), ImGui::GetContentRegionAvail().x - (icon + 4.0f) * 3.0f));
    if (ImGui::InputTextWithHint("##setName", "Name, e.g. HDG", name, 25)) {
        set.name = std::string(Utils::Trim_cai(name));
        Changed_cai();
    }
    ui::ui_tip_cai("The set's name: shown on the status line badge (S2/3 ALT) and on Home. Short is best.");
    ImGui::SameLine(0.0f, 4.0f);
    if (ui::ui_square_icon_button_cai("##up", ICON_FA_ARROW_UP, icon, mSet > 0)) {
        std::swap(p.sets[static_cast<std::size_t>(mSet)], p.sets[static_cast<std::size_t>(mSet - 1)]);
        --mSet;
        mCtx.buttonRunner.ResetCycles_cai();
        Changed_cai();
        return false;
    }
    ui::ui_tip_cai("Move the set up: it becomes set number one less (set_N commands follow the number).");
    ImGui::SameLine(0.0f, 4.0f);
    if (ui::ui_square_icon_button_cai("##down", ICON_FA_ARROW_DOWN, icon, mSet + 1 < count)) {
        std::swap(p.sets[static_cast<std::size_t>(mSet)], p.sets[static_cast<std::size_t>(mSet + 1)]);
        ++mSet;
        mCtx.buttonRunner.ResetCycles_cai();
        Changed_cai();
        return false;
    }
    ui::ui_tip_cai("Move the set down.");
    ImGui::SameLine(0.0f, 4.0f);
    if (ui::ui_square_icon_button_cai("##deleteSet", mConfirmDelete ? ICON_FA_CHECK : ICON_FA_TRASH, icon, count > 1,
                                      mConfirmDelete ? ui::theme::kError : ui::theme::kButtonOff)) {
        if (!mConfirmDelete) {
            mConfirmDelete = true;
            mConfirmUntil = ImGui::GetTime() + 3.0;
        } else {
            const std::string gone = set.name;
            p.sets.erase(p.sets.begin() + mSet);
            mSet = std::min(mSet, static_cast<int>(p.sets.size()) - 1);
            mSlot = 0;
            mConfirmDelete = false;
            mCtx.buttonRunner.ResetCycles_cai();
            Changed_cai();
            mCtx.Say_cai(fmt::format("Set \"{}\" deleted (Revert brings it back)", gone));
            return false;
        }
    }
    ui::ui_tip_cai(count <= 1 ? "A profile keeps one set at least." : mConfirmDelete ? "Click again to delete this set." : "Delete this set (click twice).");
    return true;
}

// The 16 slots of the picked set.
void ButtonSetsPage::ui_slots_cai(ButtonSet& set)
{
    ImGui::BeginChild("##slotList", ImVec2(0.0f, 0.0f));
    const float chipW = ui::ChipWidth_cai("00");
    for (int s = 1; s <= kSlots; ++s) {
        const Action& a = set.slots[static_cast<std::size_t>(s - 1)];
        ImGui::PushID(s);
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##slot", false, ImGuiSelectableFlags_AllowOverlap, ImVec2(0.0f, ImGui::GetTextLineHeight())))
            OpenSlot_cai(mSet, s);
        const std::string summary = ActionSummary_cai(a);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("smart_levers/button/%02d\n%s\nClick to edit.", s, summary.empty() ? "nothing" : summary.c_str());
        ImGui::SetCursorPos(start);
        ui::ui_chip_cai(fmt::format("{:02}", s).c_str(), KindColor_cai(a.kind));
        ImGui::SameLine(start.x + chipW + ImGui::GetStyle().ItemSpacing.x);
        // What X-Plane says: a tick (known), a cross (not known or not writable), nothing for an empty slot.
        const float markW = ImGui::GetFontSize() * 1.2f;
        const float textW = std::max(20.0f, ImGui::GetContentRegionAvail().x - markW);
        if (a.kind == ActionKind::None) {
            ImGui::TextDisabled("-");
        } else {
            ui::ui_text_ellipsis_cai(summary, textW);
            bool ok = false;
            if (a.kind == ActionKind::Command) {
                ok = mCtx.buttonRunner.KnowsCommand_cai(a.command);
            } else {
                const ButtonRunner::DatarefInfo info = mCtx.buttonRunner.DatarefInfo_cai(a.dataref);
                ok = info.known && info.writable;
            }
            ImGui::SameLine(ImGui::GetContentRegionMax().x - markW);
            if (ok)
                ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK);
            else
                ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

// The editor of the open slot.
void ButtonSetsPage::ui_editor_cai(ButtonSet& set, Action& action)
{
    (void)set;
    const int key = ((mSet * (kSlots + 1) + mSlot) * 3 + static_cast<int>(action.kind)) * 4 + static_cast<int>(action.mode);
    if (mBufferFor != key) {                               // another slot, kind or mode: the fields follow it
        const bool sameSlot = mBufferFor >= 0 && mBufferFor / 12 == key / 12;
        std::snprintf(mName, sizeof(mName), "%s", (action.kind == ActionKind::Dataref ? action.dataref : action.command).c_str());
        std::snprintf(mValues, sizeof(mValues), "%s", FormatValues_cai(action.values).c_str());
        mValuesBad = false;
        if (!sameSlot) {
            CloseFinders_cai();
            mEditing = false;
        }
        mBufferFor = key;
    }
    // ‹ Slots, the title, Test, Clear.
    if (ui::ui_button_cai(ICON_FA_CHEVRON_LEFT " Slots"))
        mSlot = 0;
    ui::ui_tip_cai("Back to the set's 16 slots.");
    if (mSlot == 0)
        return;
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    fonts::PushRole_cai(fonts::Role::Bold);
    ImGui::Text("Slot %02d", mSlot);
    fonts::PopRole_cai();
    ImGui::SameLine();
    const char* test = ICON_FA_PLAY " Test";
    const char* clear = ICON_FA_ERASER " Clear";
    const ImGuiStyle& style = ImGui::GetStyle();
    const float buttonsW = ImGui::CalcTextSize(test).x + ImGui::CalcTextSize(clear).x + style.FramePadding.x * 4.0f + style.ItemSpacing.x;
    ui::ui_text_ellipsis_cai(fmt::format("smart_levers/button/{:02}", mSlot),
                             std::max(20.0f, ImGui::GetContentRegionAvail().x - buttonsW - style.ItemSpacing.x), &ui::theme::kTextDim);
    ImGui::SameLine(ImGui::GetContentRegionMax().x - buttonsW);
    bool runnable = false;
    if (action.kind == ActionKind::Command) {
        runnable = mCtx.buttonRunner.KnowsCommand_cai(action.command);
    } else if (action.kind == ActionKind::Dataref) {
        const ButtonRunner::DatarefInfo info = mCtx.buttonRunner.DatarefInfo_cai(action.dataref);
        runnable = info.known && info.writable;
    }
    if (ui::ui_color_button_cai(test, ImVec2(0, 0), ui::theme::kSaved, runnable)) {
        mCtx.buttonRunner.Test_cai(mSet, mSlot);
        mCtx.Say_cai(fmt::format("Test: slot {:02} ran once ({})", mSlot, ActionSummary_cai(action)));
    }
    ui::ui_tip_cai("Run it once now, as a tap, to see what it does.");
    ImGui::SameLine();
    if (ui::ui_button_cai(clear, ImVec2(0, 0), action.kind != ActionKind::None)) {
        action = Action{};
        mBufferFor = -1;
        CloseFinders_cai();
        Changed_cai();
        return;
    }
    ui::ui_tip_cai("This slot does nothing in this set (Revert brings it back).");

    // What it does.
    const float labelX = LabelWidth_cai() + style.ItemSpacing.x * 2.0f;
    ui_label_cai("Does", labelX);
    const ActionKind before = action.kind;
    if (ui_choice_cai("Nothing", action.kind == ActionKind::None))
        action.kind = ActionKind::None;
    ImGui::SameLine();
    if (ui_choice_cai("Command", action.kind == ActionKind::Command))
        action.kind = ActionKind::Command;
    ImGui::SameLine();
    if (ui_choice_cai("Dataref", action.kind == ActionKind::Dataref))
        action.kind = ActionKind::Dataref;
    ImGui::SameLine();
    ui::ui_help_marker_cai("Nothing: the button is free in this set.\n"
                           "Command: an X-Plane command (or an aircraft's), as if its own button were pressed.\n"
                           "Dataref: sets a value - one value, the next of a list on each press, or a step up or down.");
    if (action.kind != before) {
        Changed_cai();
        return;                                            // the fields follow next frame
    }
    if (action.kind == ActionKind::None) {
        ui::ui_wrapped_text_cai("This slot does nothing in this set: its button is free.", &ui::theme::kTextDim);
        return;
    }
    ui_name_line_cai(action);
    if (action.kind == ActionKind::Command)
        ui_command_cai(action);
    else
        ui_dataref_cai(action);
}

// The name line.
void ButtonSetsPage::ui_name_line_cai(Action& action)
{
    const bool dref = action.kind == ActionKind::Dataref;
    std::string& name = dref ? action.dataref : action.command;
    const ImGuiStyle& style = ImGui::GetStyle();
    ui_label_cai(dref ? "Dataref" : "Command", LabelWidth_cai() + style.ItemSpacing.x * 2.0f);
    const char* find = ICON_FA_SEARCH " Find";
    const float icon = ImGui::GetFrameHeight();
    const float buttonsW = ImGui::CalcTextSize(find).x + style.FramePadding.x * 2.0f + icon + style.ItemSpacing.x * 3.0f + ImGui::GetFontSize();
    const float nameW = std::max(ui::Px_cai(80.0f), ImGui::GetContentRegionAvail().x - buttonsW);
    if (mEditing) {                                        // typed by hand: the name itself
        ImGui::SetNextItemWidth(nameW);
        if (ImGui::InputTextWithHint("##name", "sim/...", mName, sizeof(mName))) {
            name = std::string(Utils::Trim_cai(mName));
            Changed_cai();
        }
    } else {
        const std::string shown = name.empty() ? std::string("nothing yet - Find one")
                                  : dref && action.index >= 0 ? fmt::format("{}[{}]", name, action.index) : name;
        ImGui::BeginGroup();
        ImGui::AlignTextToFramePadding();
        ui::ui_text_ellipsis_cai(shown, nameW, name.empty() ? &ui::theme::kTextDim : nullptr);
        ImGui::EndGroup();
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::Dummy(ImVec2(std::max(0.0f, nameW - ImGui::GetItemRectSize().x), 0.0f));
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    bool known = false, writable = true;
    if (dref) {
        const ButtonRunner::DatarefInfo info = mCtx.buttonRunner.DatarefInfo_cai(name);
        known = info.known;
        writable = info.writable;
    } else {
        known = mCtx.buttonRunner.KnowsCommand_cai(name);
    }
    if (name.empty())
        ImGui::TextDisabled("-");
    else if (known && writable)
        ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK);
    else
        ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", name.empty() ? "Nothing chosen yet"
                                : !known  ? "X-Plane does not know this name (now) - an aircraft's own may come with the aircraft"
                                : !writable ? "Read-only: this dataref cannot be set"
                                            : "X-Plane knows it");
    ImGui::SameLine();
    if (ui::ui_button_cai(find))
        OpenFinder_cai(action);
    ui::ui_tip_cai(dref ? "Find the dataref by words: the cockpit's, X-Plane's, the plugins', your favourites."
                        : "Find the command by words: the cockpit's, X-Plane's, your favourites.");
    ImGui::SameLine();
    if (ui::ui_square_icon_button_cai("##edit", mEditing ? ICON_FA_CHECK : ICON_FA_PEN, icon, true,
                                      mEditing ? ui::theme::kButton : ui::theme::kButtonOff)) {
        mEditing = !mEditing;
        std::snprintf(mName, sizeof(mName), "%s", name.c_str());
    }
    ui::ui_tip_cai(mEditing ? "Done typing." : "Type the full name by hand (a name no list knows).");
}

// Opens the finder for `action`.
void ButtonSetsPage::OpenFinder_cai(const Action& action)
{
    const bool dref = action.kind == ActionKind::Dataref;
    // The names this profile uses already.
    std::vector<std::string> used;
    if (const ButtonProfile* p = mCtx.buttons.Active_cai())
        for (const ButtonSet& set : p->sets)
            for (const Action& a : set.slots)
                if (a.kind == action.kind) {
                    const std::string n = dref ? (a.index >= 0 ? fmt::format("{}[{}]", a.dataref, a.index) : a.dataref) : a.command;
                    if (!n.empty() && std::find(used.begin(), used.end(), n) == used.end())
                        used.push_back(n);
                }
    auto lmbda_knows = [this, dref](const std::string& name) {
        std::string plain;
        int index = -1;
        events::SplitIndex_cai(name, plain, index);
        return dref ? mCtx.buttonRunner.DatarefInfo_cai(plain).known : mCtx.buttonRunner.KnowsCommand_cai(plain);
    };
    const std::string& current = dref ? action.dataref : action.command;
    const std::string shown = dref && action.index >= 0 ? fmt::format("{}[{}]", current, action.index) : current;
    std::string setName;
    if (const ButtonProfile* p = mCtx.buttons.Active_cai(); p && mSet < static_cast<int>(p->sets.size()))
        setName = p->sets[static_cast<std::size_t>(mSet)].name;
    mEditing = false;
    (dref ? mDatarefs : mCommands)
        .Open_cai(fmt::format("Find a {} for slot {:02} ({})", dref ? "dataref" : "command", mSlot, setName), shown, std::move(used), lmbda_knows);
}

// A name picked in the finder.
void ButtonSetsPage::ApplyPick_cai(Action& action, const ui::NameFinder::Pick& pick)
{
    const bool dref = action.kind == ActionKind::Dataref;
    UseName_cai(action, pick.name);
    if (dref && pick.index >= 0)
        action.index = pick.index;                         // the cockpit names an element: "...[1]"
    // Found in the cockpit: how the cockpit uses it (values, step, min, max; a knob's other direction).
    const auto& controls = mCtx.cockpit.Controls_cai();
    mPartner.clear();
    if (pick.control >= 0 && pick.control < static_cast<int>(controls.size())) {
        const ControlFill fill = FillFromControl_cai(controls[static_cast<std::size_t>(pick.control)], static_cast<std::size_t>(pick.ref), action);
        if (fill.filled) {
            mPartner = fill.partner;
            mPartnerFor = mSet * (kSlots + 1) + mSlot;    // the slot it was found for
            mBufferFor = -1;                               // the fields show the new values
            mCtx.Say_cai(fmt::format("Slot {:02}: {} - filled in from the cockpit ({})", mSlot, pick.name, fill.what));
        }
    }
}

// Closes both finders.
void ButtonSetsPage::CloseFinders_cai()
{
    mCommands.Close_cai();
    mDatarefs.Close_cai();
}

// The command's press.
void ButtonSetsPage::ui_command_cai(Action& action)
{
    ui_label_cai("Press", LabelWidth_cai() + ImGui::GetStyle().ItemSpacing.x * 2.0f);
    const Press before = action.press;
    if (ui_choice_cai("Tap", action.press == Press::Tap))
        action.press = Press::Tap;
    ImGui::SameLine();
    if (ui_choice_cai("Repeat", action.press == Press::Repeat))
        action.press = Press::Repeat;
    ImGui::SameLine();
    if (ui_choice_cai("Hold", action.press == Press::Hold))
        action.press = Press::Hold;
    ImGui::SameLine();
    ui::ui_help_marker_cai("Tap: the command runs once per press.\n"
                           "Repeat: once, then again while the button is held - every 250 ms, faster after 1 s (50 ms) "
                           "and 3 s (10 ms). Good for heading, altitude, speed.\n"
                           "Hold: the command is held as long as the button (e.g. a starter, a 'hold' command).");
    if (action.press != before)
        Changed_cai();
    const char* what = action.press == Press::Tap      ? "Each press runs it once."
                       : action.press == Press::Repeat ? "Runs while held, faster and faster."
                                                       : "Held as long as the button is held.";
    ui::ui_wrapped_text_cai(what, &ui::theme::kTextDim);
    // A two-way cockpit control: its other command, one click onto the next free slot.
    if (!mPartner.empty() && mPartner != action.command && mPartnerFor == mSet * (kSlots + 1) + mSlot) {
        const ButtonProfile* p = mCtx.buttons.Active_cai();
        ButtonSet& set = mCtx.buttons.Active_cai()->sets[static_cast<std::size_t>(mSet)];
        int target = 0;
        for (int k = 1; k < kSlots && target == 0 && p; ++k) {
            const int s = (mSlot - 1 + k) % kSlots + 1;
            if (set.slots[static_cast<std::size_t>(s - 1)].kind == ActionKind::None)
                target = s;
        }
        ImGui::Separator();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Other direction:");
        ImGui::SameLine();
        const std::string put = target > 0 ? fmt::format("Put on slot {:02}", target) : std::string("No free slot");
        const float putW = ImGui::CalcTextSize(put.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
        ui::ui_text_ellipsis_cai(mPartner, std::max(20.0f, ImGui::GetContentRegionAvail().x - putW - ImGui::GetStyle().ItemSpacing.x),
                                 &ui::theme::kTextDim);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - putW);
        if (ui::ui_button_cai(put.c_str(), ImVec2(putW, 0), target > 0)) {
            Action other = action;
            other.command = mPartner;
            set.slots[static_cast<std::size_t>(target - 1)] = other;
            Changed_cai();
            mCtx.Say_cai(fmt::format("Slot {:02}: {} (the other direction of slot {:02})", target, mPartner, mSlot));
            mPartner.clear();
        }
        ui::ui_tip_cai("The cockpit control turns both ways: put its other command on the next free slot of this set, "
                       "with the same press.");
    }
}

// The dataref's index and mode.
void ButtonSetsPage::ui_dataref_cai(Action& action)
{
    const ButtonRunner::DatarefInfo info = mCtx.buttonRunner.DatarefInfo_cai(action.dataref, action.index);
    const float labelX = LabelWidth_cai() + ImGui::GetStyle().ItemSpacing.x * 2.0f;
    if (info.known)
        ui::ui_wrapped_text_cai(fmt::format("{}{} - now {:g}", info.type, info.writable ? "" : " - read-only: it cannot be set", info.value),
                                info.writable ? &ui::theme::kTextDim : &ui::theme::kErrorText);
    // An array: one element, or all.
    if (info.array || action.index >= 0) {
        ui_label_cai("Element", labelX);
        int index = action.index;
        ImGui::SetNextItemWidth(ui::Px_cai(100.0f));
        if (ImGui::InputInt("##index", &index)) {
            action.index = std::clamp(index, -1, info.count > 0 ? info.count - 1 : 999);
            Changed_cai();
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", action.index < 0 ? "-1: every element" : fmt::format("of 0..{}", std::max(0, info.count - 1)).c_str());
        ImGui::SameLine();
        ui::ui_help_marker_cai("The dataref is a list (an array), e.g. one value per engine or light. Pick its element "
                               "(0 is the first), or -1 to set every element to the same value.");
    }
    // The mode.
    ui_label_cai("Mode", labelX);
    const DrefMode before = action.mode;
    if (ui_choice_cai("Set", action.mode == DrefMode::Set))
        action.mode = DrefMode::Set;
    ImGui::SameLine();
    if (ui_choice_cai("Cycle", action.mode == DrefMode::Cycle))
        action.mode = DrefMode::Cycle;
    ImGui::SameLine();
    if (ui_choice_cai("Step", action.mode == DrefMode::Step))
        action.mode = DrefMode::Step;
    ImGui::SameLine();
    if (ui_choice_cai("Hold", action.mode == DrefMode::Hold))
        action.mode = DrefMode::Hold;
    ImGui::SameLine();
    ui::ui_help_marker_cai("Set: each press writes the same value.\n"
                           "Cycle: each press writes the value after the one it has now (so two values toggle), or "
                           "the first.\n"
                           "Step: each press adds the step (a negative step goes down), kept between min and max, or "
                           "wrapped round to the other end.\n"
                           "Hold: one value while the button is held, another when it is let go (a push button).");
    if (action.mode != before) {
        if (action.mode == DrefMode::Step && before != DrefMode::Step && info.known && action.max == 1.0 && action.min == 0.0)
            action.max = std::max(1.0, info.value);        // a first guess at the range
        if (action.mode == DrefMode::Hold && action.values.size() != 2)
            action.values = {1.0, 0.0};                    // held 1, let go 0
        Changed_cai();
        return;                                            // the values field follows next frame
    }
    const float nowW = ImGui::CalcTextSize("+ Now").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    switch (action.mode) {
        case DrefMode::Set: {
            ui_label_cai("Value", labelX);
            double v = action.values.empty() ? 0.0 : action.values.front();
            ImGui::SetNextItemWidth(ui::Px_cai(120.0f));
            if (ImGui::InputDouble("##value", &v, 0.0, 0.0, "%g")) {
                action.values = {v};
                Changed_cai();
            }
            ImGui::SameLine();
            if (ui::ui_button_cai("Now", ImVec2(0, 0), info.known)) {
                action.values = {info.value};
                Changed_cai();
            }
            ui::ui_tip_cai("Take the dataref's value now (set it in the cockpit first).");
            break;
        }
        case DrefMode::Cycle: {
            ui_label_cai("Values", labelX);
            ImGui::SetNextItemWidth(std::max(ui::Px_cai(80.0f), ImGui::GetContentRegionAvail().x - nowW - ImGui::GetFontSize() * 1.5f
                                                                     - ImGui::GetStyle().ItemSpacing.x * 2.0f));
            if (ImGui::InputTextWithHint("##values", "0, 1, 2", mValues, sizeof(mValues))) {
                std::vector<double> values;
                mValuesBad = !ParseValues_cai(mValues, values);
                if (!mValuesBad) {
                    action.values = std::move(values);
                    Changed_cai();
                }
            }
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            if (mValuesBad)
                ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
            else
                ImGui::TextColored(ui::theme::kSavedText, "%zu", action.values.size());
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", mValuesBad ? "Not all numbers: the values before are kept" : "Values in the cycle");
            ImGui::SameLine();
            if (ui::ui_button_cai("+ Now", ImVec2(nowW, 0), info.known)) {
                action.values.push_back(info.value);
                std::snprintf(mValues, sizeof(mValues), "%s", FormatValues_cai(action.values).c_str());
                mValuesBad = false;
                Changed_cai();
            }
            ui::ui_tip_cai("Add the dataref's value now to the end of the list (set it in the cockpit, then press).");
            ui::ui_wrapped_text_cai("Each press writes the value after the one it has now (two values: a toggle); when its "
                                    "value is not in the list, the first.", &ui::theme::kTextDim);
            break;
        }
        case DrefMode::Step: {
            const float fieldW = ui::Px_cai(80.0f);
            bool changed = false;
            ui_label_cai("Step", labelX);
            ImGui::SetNextItemWidth(fieldW);
            changed |= ImGui::InputDouble("##step", &action.step, 0.0, 0.0, "%g");
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("per press (negative: down)");
            ui_label_cai("Min", labelX);
            ImGui::SetNextItemWidth(fieldW);
            changed |= ImGui::InputDouble("##min", &action.min, 0.0, 0.0, "%g");
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Max");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(fieldW);
            changed |= ImGui::InputDouble("##max", &action.max, 0.0, 0.0, "%g");
            ui_label_cai("Wrap", labelX);
            changed |= ui::ui_switch_cai("##wrap", action.wrap);
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", action.wrap ? "past the end: to the other end" : "stops at min and max");
            if (changed)
                Changed_cai();
            break;
        }
        case DrefMode::Hold: {
            if (action.values.size() != 2)
                action.values = {action.values.empty() ? 1.0 : action.values[0], 0.0};
            const float fieldW = ui::Px_cai(80.0f);
            bool changed = false;
            ui_label_cai("Held", labelX);
            ImGui::SetNextItemWidth(fieldW);
            changed |= ImGui::InputDouble("##held", &action.values[0], 0.0, 0.0, "%g");
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Let go");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(fieldW);
            changed |= ImGui::InputDouble("##released", &action.values[1], 0.0, 0.0, "%g");
            if (changed)
                Changed_cai();
            ui::ui_wrapped_text_cai("The first value while the button is held, the second when it is let go. Test holds it "
                                    "for a moment.", &ui::theme::kTextDim);
            break;
        }
    }
}

// Revert / Save.
void ButtonSetsPage::ui_save_bar_cai()
{
    const bool changed = mCtx.buttons.Changed_cai();
    const float half = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai("Revert", ImVec2(half, 0), changed)) {
        std::string error;
        if (mCtx.buttons.RevertActive_cai(error))
            mCtx.Say_cai("Changes dropped");
        else
            mCtx.Say_cai(error, true);
        mBufferFor = -1;
        CloseFinders_cai();
        mCtx.buttonRunner.ResetCycles_cai();
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai(changed ? "Save profile" : ICON_FA_CHECK " Saved", ImVec2(half, 0),
                                changed ? ui::theme::kChanged : ui::theme::kSaved, changed)) {
        std::string error;
        if (mCtx.buttons.SaveActive_cai(error))
            mCtx.Say_cai("Saved");
        else
            mCtx.Say_cai(error, true);
    }
}

// A small segmented choice button: the chosen one is blue with a tick (shape, not colour alone).
bool ButtonSetsPage::ui_choice_cai(const char* label, bool chosen)
{
    const std::string text = fmt::format("{}{}##{}", chosen ? ICON_FA_CHECK " " : "", label, label);
    return ui::ui_color_button_cai(text.c_str(), ImVec2(0, 0), chosen ? ui::theme::kButton : ui::theme::kButtonOff);
}

// The action's name becomes `name`.
void ButtonSetsPage::UseName_cai(Action& action, const std::string& name)
{
    (action.kind == ActionKind::Dataref ? action.dataref : action.command) = name;
    CloseFinders_cai();
    std::snprintf(mName, sizeof(mName), "%s", name.c_str());
    Changed_cai();
    mCtx.Say_cai(fmt::format("Slot {:02}: {}", mSlot, name));
}

// Marks the profile changed.
void ButtonSetsPage::Changed_cai()
{
    mCtx.buttons.MarkChanged_cai();
}

} // namespace sl::shifter
