// smart_levers - step 2, Levers: collect every physical lever of the profile, then go on to mapping
//
// Left: the profile's levers - a delete icon before each name (click twice: "Sure?"), the axis under
// it with a detach icon before it (or "no axis") - and below them the "+ New lever" button: it un-picks
// the lever, listens again, and puts the cursor in the name field.
// Right, a two-line header that does not scroll:
//   line 1  (?), the status ("Listening..." / "Found: 54"), Listen again (an icon), and the action
//           for what is picked on the left: "+ Add" (no lever picked), "Give" 
//           (a detached lever: everything it had comes back), "Move ... to 54" (a lever with an
//           axis: one step, its mappings and events stay);
//   line 2  the picked item's settings: Name (orange when detached), Reversed, "bound in X-Plane",
//           and the lever's position.
// Below: the axes table, its header row fixed, the rows scroll; used axes are green, named after
// their lever. "Done: continue to mapping" leaves the page.

#pragma once

#include <set>
#include <string>

#include "imgui.h"
#include "app/PageContext.h"
#include "levers/engine/LeverMath.h"

namespace sl::profile { struct Profile; }

namespace sl::pages {

class LeversPage {
public:
    explicit LeversPage(PageContext& context);

    // Draws the page (feeds the learner every frame it is shown).
    void ui_draw_cai();
    // Starts listening again (the page was opened, or a lever was added).
    void Restart_cai();

private:
    // The levers list on the left.
    void ui_lever_list_cai(profile::Profile& p);
    // Line 1: help, status, Listen again, the action.
    void ui_action_line_cai(profile::Profile& p, int best);
    // The header for "+ New lever".
    void ui_new_header_cai(profile::Profile& p, int best);
    // The header for a lever (with an axis or detached).
    void ui_lever_header_cai(profile::Profile& p, profile::Lever& lever, int best);
    // The axes table.
    void ui_axes_cai(const profile::Profile& p, int best);
    // Why `axis` cannot be given now ("" = it can).
    std::string WhyNot_cai(const profile::Profile& p, int axis) const;
    // Gives `axis` to a new lever (mSelected empty) or to the detached lever mSelected.
    void AddLever_cai(profile::Profile& p, int axis);
    // The first "Lever X" name not taken.
    std::string FreeName_cai(const profile::Profile& p) const;

    // The advanced settings of the picked lever (the dead zones), in a popup inside the page.
    void ui_advanced_cai(profile::Profile& p, const ImVec2& pagePos, const ImVec2& pageSize);

    PageContext&        mCtx;
    levers::AxisLearner mLearner;
    int                 mPicked = -1;        // a row the user clicked (-1 = the learner's pick)
    char                mName[64] = {};
    bool                mReversed = false;
    std::string         mSelected;           // the lever picked on the left; empty = "+ New lever"; set only by a click on the tree
    bool                mStart = true;       // start listening on the next frame
    std::string         mNameFor;            // the lever id mRename belongs to
    char                mRename[64] = {};
    std::string         mConfirmDelete;      // the lever id waiting for "Sure?" (its delete icon clicked once)
    double              mConfirmUntil = 0.0; // "Sure?" goes back to the delete icon after this time
    int                 mTakenAxis = -1;     // the found axis that is already a lever, and since when
    double              mTakenSince = 0.0;   // (after 3 s it listens again)
    bool                mFocusName = false;  // put the cursor in the name field on the next frame
    int                 mBoundConfirmAxis = -1; // the bound axis waiting for "Sure?" on the action button
    double              mBoundConfirmUntil = 0.0;
    std::set<int>       mKnownAxes;          // axes once used by a lever or moved: shown even when they rest at 0
    bool                mOpenAdvanced = false; // the cog was clicked: open the popup on this frame
};

} // namespace sl::pages
