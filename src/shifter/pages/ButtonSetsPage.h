// smart_levers - Button Shifter step 2, Sets: the sets of the profile in use, and what each slot does
//
// Left: the sets (the one in use: a tick), + New set and Copy. Right: the picked set - its name, move up / down,
// Delete - and its 16 slots (number, what it does, known to X-Plane or not). A click on a slot opens its editor in
// the same panel: Nothing / Command (tap, repeat, hold) / Dataref (set, cycle, step; an array element or all), Test,
// Clear, and Find: the finder over the page's full width - X-Plane's, the cockpit's and the plugins' names,
// searched by words (NameFinder; no popup, VR safe).
// Save / Revert at the bottom. Edits work at once; Save writes the file.

#pragma once

#include <string>

#include "app/PageContext.h"
#include "core/commands/NameFinder.h"
#include "shifter/model/ButtonProfile.h"

namespace sl::shifter {

class ButtonSetsPage {
public:
    explicit ButtonSetsPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();
    // Opens slot `slot` (1-based) of set `setIndex` (0-based) in the editor (from the Test page).
    void OpenSlot_cai(int setIndex, int slot);

private:
    // The sets, + New set and Copy.
    void ui_sets_cai(ButtonProfile& p);
    // The picked set's title line: number, name, up / down, Delete. False when it was deleted.
    bool ui_set_title_cai(ButtonProfile& p);
    // The 16 slots of the picked set.
    void ui_slots_cai(ButtonSet& set);
    // The editor of the open slot.
    void ui_editor_cai(ButtonSet& set, Action& action);
    // The command / dataref name line: the name (or the field, typing by hand), known or not, Find, the pen.
    void ui_name_line_cai(Action& action);
    // Opens the finder for `action` (Find).
    void OpenFinder_cai(const Action& action);
    // A name picked in the finder: the name, an element, the cockpit's fill-in.
    void ApplyPick_cai(Action& action, const ui::NameFinder::Pick& pick);
    // Closes both finders.
    void CloseFinders_cai();
    // The command's press: tap / repeat / hold.
    void ui_command_cai(Action& action);
    // The dataref's index and mode with its values.
    void ui_dataref_cai(Action& action);
    // Revert / Save.
    void ui_save_bar_cai();
    // A small segmented choice button; true when clicked.
    static bool ui_choice_cai(const char* label, bool chosen);
    // `action`'s name (command or dataref) becomes `name`.
    void UseName_cai(Action& action, const std::string& name);
    // Marks the profile changed.
    void Changed_cai();

    PageContext& mCtx;
    int          mSet = 0;               // the set picked (0-based)
    int          mSlot = 0;              // the slot open in the editor (1-based, 0: the slot list)
    bool         mEditing = false;       // the name typed by hand (the pen)
    char         mName[256] = {};        // the command / dataref field (typing by hand)
    char         mValues[256] = {};      // Set / Cycle: the values typed
    bool         mValuesBad = false;     // the values typed are not all numbers
    int          mBufferFor = -1;        // which slot and kind the two fields belong to
    const void*  mProfileSeen = nullptr; // another profile in use: back to its first set, the slot list
    int          mProfileIndex = -1;
    std::string  mPartner;               // a two-way cockpit control's other command (offered for another slot)
    int          mPartnerFor = -1;       // the slot it was found for (set * 17 + slot)
    bool         mConfirmDelete = false;
    double       mConfirmUntil = 0.0;
    ui::NameFinder mCommands;            // Find: the cards to find a name by words
    ui::NameFinder mDatarefs;
};

} // namespace sl::shifter
