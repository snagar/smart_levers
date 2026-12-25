// smart_levers - Home: where the window opens - two large tiles, Smart Levers and Button Shifter
//
// Each tile shows what that part does and its live state (the profile in use, running / paused, the shift
// layer). A click goes into that part; a small Home icon at the start of each part's step strip comes back.
// Donate and About are here, under the tiles.

#pragma once

#include <functional>
#include <string>

#include "app/PageContext.h"

namespace sl::pages {

class HomePage {
public:
    explicit HomePage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();
    // Opens the About popup (the window owns it).
    void SetOpenAbout_cai(std::function<void()> open) { mOpenAbout = std::move(open); }

private:
    // One tile: icon, title, what it does, its state (`stateOk` = a green dot, else grey). True when clicked.
    bool ui_tile_cai(const char* id, const char* icon, const char* title, const char* what, const std::string& state,
                     bool stateOk, float width, float height);

    PageContext&          mCtx;
    std::function<void()> mOpenAbout;
};

} // namespace sl::pages
