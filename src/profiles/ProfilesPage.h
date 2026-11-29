// smart_levers - step 1, Profiles: the named lever setups, and the one in use
//
// Left: the list (it scrolls), the name field for New / Duplicate / Rename, the buttons, and a
// bar with Donate and About that stays in view however many profiles there are.
// Right: the profile picked in the list - the aircraft it was used in, its mappings with an
// on / off switch each (All on / All off), and "Activate profile on this aircraft".

#pragma once

#include <functional>
#include <string>

#include "PageContext.h"

namespace sl::pages {

class ProfilesPage {
public:
    explicit ProfilesPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();
    // What the About button calls.
    void SetOpenAbout_cai(std::function<void()> open) { mOpenAbout = std::move(open); }

private:
    enum class NameMode { None, New, Duplicate, Rename };

    // The list, the name field, the buttons and the Donate / About bar.
    void ui_list_cai();
    // The picked profile.
    void ui_details_cai();
    // Starts typing a name for `mode`.
    void BeginName_cai(NameMode mode);
    // Does what the name field was opened for.
    void ApplyName_cai();

    PageContext&          mCtx;
    std::function<void()> mOpenAbout;
    int                   mPicked = -1;          // the profile shown on the right
    NameMode              mNameMode = NameMode::None;
    char                  mName[96] = {};
    bool                  mFocusName = false;
    bool                  mConfirmDelete = false;
};

} // namespace sl::pages
