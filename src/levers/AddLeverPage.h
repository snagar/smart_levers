// smart_levers - step 2, Add a lever: move the physical lever, the axis that moves most is picked
//
// Lists the axes X-Plane has that are bound or not resting at 0, with their X-Plane role number
// and live value. A click on a row picks that axis instead. The new lever gets a throttle mapping
// (no engines yet) and the Mappings page opens on it.

#pragma once

#include <string>

#include "PageContext.h"
#include "shared/levers/LeverMath.h"

namespace sl::pages {

class AddLeverPage {
public:
    explicit AddLeverPage(PageContext& context);

    // Draws the page (feeds the learner every frame it is shown).
    void ui_draw_cai();
    // Starts listening again (the page was opened).
    void Restart_cai();

private:
    // The table of axes.
    void ui_axes_cai(int best);
    // Adds the lever to the profile in use and opens Mappings.
    void AddLever_cai(int axis);

    PageContext&         mCtx;
    levers::AxisLearner  mLearner;
    int                  mPicked = -1;      // a row the user clicked (-1 = the learner's pick)
    char                 mName[64] = {};
    bool                 mReversed = false;
    bool                 mStart = true;     // start listening on the next frame (the axes are read then)
};

} // namespace sl::pages
