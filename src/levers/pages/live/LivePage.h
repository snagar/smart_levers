// smart_levers - step 4, Check live: each lever's position, and what is written to each engine
//
// Left: one bar per lever with an axis (its position; the raw hardware as an orange tick), what it drives,
// and why nothing runs when nothing does. Right: one group per type, in the order of the levers
// (the types no lever drives last): a bar per engine, 4 to a row and wrapping, with a mark - ok, held N/s (something
// else moves it back), 2 (two levers), or "-" (no lever: X-Plane keeps it). Pause is on the status line.

#pragma once

#include "app/PageContext.h"
#include "levers/model/Profile.h"

namespace sl::pages {

class LivePage {
public:
    explicit LivePage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    // The levers: one bar each, and why nothing runs.
    void ui_levers_cai();
    // The right side: one group per type, in the levers' order.
    void ui_engines_cai();
    // One type's group: a bar per engine, 4 to a row; true when one is held.
    bool ui_group_cai(profile::Kind kind, bool first);

    PageContext& mCtx;
};

} // namespace sl::pages
