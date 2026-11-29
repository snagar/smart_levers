// smart_levers - step 4, Check live: raw axis -> output per engine, and whether X-Plane follows
//
// Left: each lever's raw value and position, what Smart Levers has taken over, Pause / Resume.
// Right: one bar per engine with what was written, and a state under it: "follows", "held N/s"
// (something else moves it back: the aircraft's plugin or an axis still bound in X-Plane), or
// "X-Plane" (no mapping drives it: its cockpit lever is used).

#pragma once

#include "PageContext.h"

namespace sl::pages {

class LivePage {
public:
    explicit LivePage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    // The levers and the takeover.
    void ui_levers_cai();
    // The engine bars.
    void ui_engines_cai();

    PageContext& mCtx;
};

} // namespace sl::pages
