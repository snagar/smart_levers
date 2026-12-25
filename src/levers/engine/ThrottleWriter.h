// smart_levers - takes over X-Plane's throttles and writes them from the levers, every frame
//
// While a profile with a throttle mapping runs:
//   * sim/operation/override/override_throttles = 1 (the value before is saved and put back);
//   * per engine, sim/flightmodel/engine/ENGN_thro_use = the lever's output (the override's
//     dataref, per DataRefs.txt), and sim/cockpit2/engine/actuators/throttle_ratio too, so the
//     cockpit lever moves with the hardware;
//   * engines no mapping drives follow their cockpit lever (throttle_ratio: the mouse, or an axis
//     X-Plane still has bound), so the override does not freeze them.
// "Held": each frame the values written last frame are read back; when something else (the
// aircraft's own plugin, an axis still bound) moved them, it is counted - "held N/s" on Check live.
// The prop and mixture handles are written by two HandleWriters, and the lever events run by an EventRunner,
// all ticked and stopped from here.
// The override is given back when paused, when nothing is mapped, on an aircraft change and when
// the plugin stops.

#pragma once

#include <array>
#include <string>
#include <vector>

#include "XPLMDataAccess.h"

#include "core/SharedInfo.h"
#include "levers/engine/EventRunner.h"
#include "levers/engine/HandleWriter.h"
#include "levers/engine/WriterStatus.h"
#include "levers/engine/LeverMath.h"
#include "levers/engine/Shift.h"
#include "levers/model/Profile.h"

namespace sl::engine {

using ThrottleStatus = WriterStatus;

class ThrottleWriter {
public:
    ThrottleWriter();
    ~ThrottleWriter();

    // Every frame: writes the throttles from `profile` when `run`, else gives them back.
    void Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run);
    // Gives the throttles back to X-Plane (the override as it was). `why` goes to the log.
    void Release_cai(const char* why);
    // The engines of the user's aircraft (1..16).
    int Engines_cai();
    // What Check live shows.
    const ThrottleStatus& Status_cai() const { return mStatus; }
    // What Check live shows for `kind` (Throttle, Prop, Mixture).
    const WriterStatus& StatusOf_cai(profile::Kind kind) const;
    // The lever events (ticked and stopped with the levers).
    EventRunner& Events_cai() { return mEvents; }
    // The shift layer (the commands move it; the writers follow it).
    levers::Shift& Shift_cai() { return mShift; }
    // The layer written now (inside the active profile's layers).
    int Layer_cai() const { return mStatus.layer; }

private:
    // Finds the datarefs (once).
    void Find_cai();

    bool                                 mFound = false;
    XPLMDataRef                          mOverride = nullptr;
    XPLMDataRef                          mThrottleUse = nullptr;   // ENGN_thro_use
    XPLMDataRef                          mThrottleRatio = nullptr; // the cockpit lever
    XPLMDataRef                          mEngines = nullptr;
    int                                  mOverrideBefore = 0;
    ThrottleStatus                       mStatus;
    std::array<float, info::kMaxEngines> mLastUse{};
    std::array<float, info::kMaxEngines> mLastRatio{};
    bool                                 mWroteLast = false;
    std::array<int, info::kMaxEngines>   mHeldCount{};
    double                               mWindowStart = 0.0;     // the held counts' second
    HandleWriter                         mProp;                  // the prop handles (no override)
    HandleWriter                         mMixture;               // the mixture handles (no override)
    EventRunner                          mEvents;                // the lever events: commands
    levers::Shift                        mShift;                 // the shift layer
    const profile::Profile*              mShiftProfile = nullptr; // a new profile starts in layer 1
    int                                  mLayer = 0;             // the layer written last frame (0: none yet)
    std::array<levers::Pickup, info::kMaxEngines> mPickup{};     // after a shift: waits for the lever
    std::array<float, info::kMaxEngines> mHold{};                // the value each throttle was left at
    std::array<bool, info::kMaxEngines>  mHoldValid{};
};

} // namespace sl::engine
