// smart_levers - Button Shifter: the main page (a placeholder until the Button Shifter is built)

#include "shifter/pages/ShifterPage.h"

#include "imgui.h"

#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"

namespace sl::shifter {

ShifterPage::ShifterPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void ShifterPage::ui_draw_cai()
{
    (void)mCtx;
    ui::ui_wrapped_text_cai("The Button Shifter's screens (button profiles, sets, the slot editor, Find my button) come in "
                            "the next build.\n\nAlready there, to bind in X-Plane's joystick settings:\n"
                            "- smart_levers/button/01 .. 16: the slots - bind your hardware buttons to them;\n"
                            "- smart_levers/set/next, previous, set_1 .. 20, hold_1 .. 20: move between the sets.\n\n"
                            "Button profiles are kept in the plugin's profiles/buttons/ folder.",
                            &ui::theme::kTextDim);
}

} // namespace sl::shifter
