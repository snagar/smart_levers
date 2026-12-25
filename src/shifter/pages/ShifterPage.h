// smart_levers - Button Shifter: the main page (a placeholder until the Button Shifter is built)

#pragma once

#include "app/PageContext.h"

namespace sl::shifter {

class ShifterPage {
public:
    explicit ShifterPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    PageContext& mCtx;
};

} // namespace sl::shifter
