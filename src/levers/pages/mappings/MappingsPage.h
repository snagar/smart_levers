// smart_levers - step 3, Mappings: what each lever drives, on which engines
//
// Left: the profile's levers (pick one; adding, renaming, detaching and the dead zones are on step 2). Right: a
// read-only header (name, axis, Reversed, the live position), the engine split presets (2+ levers), and the Drives list:
// one type per lever (Throttle, Prop or Mixture; a click on a name picks it). Save writes the profile, Revert drops the edits.

#pragma once

#include <string>

#include "app/PageContext.h"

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
    // The picked lever: the header, the engine split, the Drives list.
    void ui_lever_cai(profile::Profile& p, profile::Lever& lever);
    // The header: name (read-only), axis, Reversed, the live position.
    void ui_header_cai(profile::Lever& lever);
    // How this aircraft's prop lever works, for the Prop row.
    std::string PropNote_cai() const;
    // The shift layers: how many, Pickup, the layer edited.
    void ui_layers_cai(profile::Profile& p);
    // The engine split presets (shown with 2+ attached levers).
    void ui_split_cai(profile::Profile& p, profile::Lever& lever, int engines);
    // The Drives list: one row per type.
    void ui_drives_cai(profile::Lever& lever, int engines);
    // Engines driven by two levers: an orange line above Drives.
    void ui_conflicts_cai(const profile::Profile& p, int engines);
    // Save / Revert and the next step.
    void ui_save_bar_cai(profile::Profile& p, int engines);

    PageContext& mCtx;
    int          mLayer = 1;          // the shift layer edited
};

} // namespace sl::pages
