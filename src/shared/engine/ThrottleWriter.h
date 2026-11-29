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
// The override is given back when paused, when nothing is mapped, on an aircraft change and when
// the plugin stops.

#pragma once

#include <array>
#include <string>
#include <vector>

#include "XPLMDataAccess.h"

#include "SharedInfo.h"
#include "shared/profile/Profile.h"

namespace sl::engine {

// What Check live shows.
struct ThrottleStatus {
    bool                                 taking = false;         // the override is ours now
    bool                                 overrideWasOn = false;  // it was already on when we took it (another plugin?)
    bool                                 available = true;       // the datarefs exist
    int                                  engines = 0;
    std::array<float, info::kMaxEngines> written{};              // what we wrote this frame
    std::array<bool, info::kMaxEngines>  mapped{};
    std::array<int, info::kMaxEngines>   drivers{};              // mappings on the engine (more than 1: a conflict)
    std::array<int, info::kMaxEngines>   heldPerSecond{};        // frames something else moved it, last second
};

class ThrottleWriter {
public:
    ~ThrottleWriter();

    // Every frame: writes the throttles from `profile` when `run`, else gives them back.
    void Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run);
    // Gives the throttles back to X-Plane (the override as it was). `why` goes to the log.
    void Release_cai(const char* why);
    // The engines of the user's aircraft (1..16).
    int Engines_cai();
    // What Check live shows.
    const ThrottleStatus& Status_cai() const { return mStatus; }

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
};

} // namespace sl::engine
