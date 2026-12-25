// smart_levers - the pickup helper: a small window that shows where to move the levers after a shift
//
// No decoration, half transparent, managed by the plugin (never by the user's window list). After a shift it
// shows while any cockpit lever waits for pickup: one row per waiting engine - "Lever A > Prop 1", a bar with
// the cockpit lever's position (a triangle), your lever's position (a line) and an arrow for the way to move -
// and hides once all are picked up, or after 4 s. A shift with nothing to pick up flashes "Layer N" for 2 s
// (the profile can switch that off). 2D: top centre of the main screen until dragged (the spot is saved in the
// ini). VR: in front of the user.

#pragma once

#include <string>
#include <vector>

#include "ImgWindow.h"

namespace sl::profile {
class ProfileSet;
}
namespace sl::engine {
class Axes;
class ThrottleWriter;
}
namespace sl::settings {
struct Settings;
}

namespace sl {

class PickupOverlay : public ImgWindow {
public:
    PickupOverlay(profile::ProfileSet& profiles, engine::ThrottleWriter& throttles, engine::Axes& axes, settings::Settings& settings);

    // Every frame: decides whether it shows, and what.
    void Update_cai(bool inVr);

protected:
    ImGuiWindowFlags_ beforeBegin() override;
    void buildInterface() override;

private:
    struct Row {
        std::string label;      // "Lever A > Prop 1"
        float       lever = 0;  // your lever now (0..1)
        float       target = 0; // the cockpit lever (0..1)
    };
    // The rows waiting for pickup now.
    std::vector<Row> Rows_cai() const;
    // Shows or hides (and places it on the way up).
    void Show_cai(bool show, bool inVr, int rows);
    // Remembers where it was dragged (2D).
    void RememberPlace_cai();

    profile::ProfileSet&    mProfiles;
    engine::ThrottleWriter& mThrottles;
    engine::Axes&           mAxes;
    settings::Settings&     mSettings;
    std::vector<Row>        mRows;
    int                     mLayer = 0;          // the layer last frame (0: none yet)
    double                  mSince = 0.0;        // when the last shift happened
    bool                    mFlash = false;      // the shift had nothing to pick up: "Layer N" only
    bool                    mShown = false;
    int                     mShownRows = -1;
};

} // namespace sl
