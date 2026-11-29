// smart_levers - step 3, Mappings: what each lever drives, on which engines
//
// Left: the profile's levers (pick one, add, remove). Right: the picked lever - its name, the
// hardware settings (Reversed, dead zone, the live position), and one row per kind with an on/off
// switch, the engine badges (click one to add or remove it), the target and Invert. This build
// drives the throttles (X-Plane's standard datarefs); reverse, prop and mixture come later.
// Group presets share the engines among the levers. Save writes the profile, Revert drops the edits.

#pragma once

#include "PageContext.h"

namespace sl::profile { struct Lever; struct Profile; }

namespace sl::pages {

class MappingsPage {
public:
    explicit MappingsPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    // The levers list.
    void ui_levers_cai(profile::Profile& p);
    // The picked lever.
    void ui_lever_cai(profile::Profile& p, profile::Lever& lever);
    // The throttle row of `lever`.
    void ui_throttle_row_cai(profile::Lever& lever, int engines);
    // Save / Revert and the conflicts line.
    void ui_save_bar_cai(profile::Profile& p, int engines);

    PageContext& mCtx;
    bool         mConfirmRemove = false;
    char         mName[64] = {};
    std::string  mNameFor;          // the lever id mName belongs to
};

} // namespace sl::pages
