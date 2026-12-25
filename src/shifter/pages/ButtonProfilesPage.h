// smart_levers - Button Shifter step 1, Button profile: the named button setups, and the one in use
//
// Left: the list (in use: a tick; "default" and "this aircraft" tags), the name field and [+ New] [Duplicate].
// Right: the picked profile - its name with Rename / Delete, Activate or Release, "Sets >", the two switches that
// pick it by itself (for this aircraft / the default for aircraft with none of their own), and its sets.
// Save / Revert show while the profile in use has changes.

#pragma once

#include "app/PageContext.h"

namespace sl::shifter {

class ButtonProfilesPage {
public:
    explicit ButtonProfilesPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    enum class NameMode { None, New, Duplicate, Rename };

    // The list, the name field, New / Duplicate.
    void ui_list_cai();
    // The picked profile.
    void ui_details_cai();
    // Save / Revert of the profile in use.
    void ui_save_bar_cai();
    // Profile `index` in use now.
    bool Activate_cai(int index);
    // Starts typing a name for `mode`.
    void BeginName_cai(NameMode mode);
    // Does what the name field was opened for.
    void ApplyName_cai();

    PageContext& mCtx;
    int          mPicked = -1;           // the profile shown on the right
    NameMode     mNameMode = NameMode::None;
    char         mName[96] = {};
    bool         mFocusName = false;
    bool         mConfirmDelete = false;
    double       mConfirmUntil = 0.0;    // "Sure?" goes back to the delete icon after this time
};

} // namespace sl::shifter
