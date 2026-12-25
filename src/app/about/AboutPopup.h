// smart_levers - the About popup (from the About button on step 1)
//
// Name and version, the plugin log's detail, the profiles folder, Designed / Coded by, Donate,
// and the libraries. A modal popup inside the main window; it scrolls when the window is small.

#pragma once

#include "app/PageContext.h"

namespace sl::pages {

class AboutPopup {
public:
    explicit AboutPopup(PageContext& context);

    // Opens it on the next frame.
    void Open_cai() { mOpen = true; }
    // Draws it while open (call every frame, inside the window).
    void ui_draw_cai();

private:
    PageContext& mCtx;
    bool         mOpen = false;
};

} // namespace sl::pages
