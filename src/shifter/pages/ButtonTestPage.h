// smart_levers - Button Shifter step 3, Test: "Find my button"
//
// The set in use (with < and > to change it, as the set commands do) and its 16 slots as a 4 x 4 grid. Pressing a
// hardware button bound to a slot command lights its tile for 2 seconds (a thick outline and a filled dot); a held
// Repeat / Hold fills the tile while held. A click on a tile opens the slot in the Sets editor.

#pragma once

#include <functional>

#include "app/PageContext.h"

namespace sl::shifter {

class ButtonTestPage {
public:
    explicit ButtonTestPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();
    // What a click on a tile calls: open slot (1-based) of set (0-based) in the editor.
    void SetOpenSlot_cai(std::function<void(int, int)> open) { mOpenSlot = std::move(open); }

private:
    // The set line: < Set 2/3 ALT >.
    void ui_set_line_cai(int sets);
    // The 4 x 4 grid of slots.
    void ui_grid_cai(int setIndex);

    PageContext&                  mCtx;
    std::function<void(int, int)> mOpenSlot;
};

} // namespace sl::shifter
