// smart_levers - step 1, Profiles: the named lever setups, and the one being updated
//
// Left: the list (it scrolls), the name field and [+ New] [Duplicate], which stay in view (Donate and About are
// on Home since 0.2). Right: the picked profile - its name with Rename / Delete, Update (it becomes the profile in
// use and the other steps open) or Exit update (Save / Discard first when changed; the profile keeps running),
// the aircraft it was used in, and its mappings with a switch each while it is being updated.

#pragma once

#include <functional>
#include <string>

#include "app/PageContext.h"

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

    // The list, the name field, New / Duplicate (Donate and About are on Home).
    void ui_list_cai();
    // The picked profile: name, Rename / Delete, Update or Exit update, what it holds.
    void ui_details_cai();
    // Starts typing a name for `mode`.
    void BeginName_cai(NameMode mode);
    // Does what the name field was opened for.
    void ApplyName_cai();
    // Profile `index` becomes the profile in use on this aircraft (no editing).
    bool Activate_cai(int index);
    // Update mode on profile `index`: it becomes the profile in use on this aircraft.
    void StartUpdate_cai(int index);
    // Exit update: at once, or after Save / Discard when there are changes.
    void RequestExit_cai();
    // Leaves update mode (the profile keeps running).
    void FinishExit_cai();
    // The "Unsaved changes" popup.
    void ui_exit_popup_cai();

    PageContext&          mCtx;
    std::function<void()> mOpenAbout;
    int                   mPicked = -1;          // the profile shown on the right
    NameMode              mNameMode = NameMode::None;
    char                  mName[96] = {};
    bool                  mFocusName = false;
    bool                  mConfirmDelete = false;
    double                mConfirmUntil = 0.0;   // "Sure?" goes back to the delete icon after this time
    bool                  mOpenExit = false;     // open the "Unsaved changes" popup on this frame
};

} // namespace sl::pages
