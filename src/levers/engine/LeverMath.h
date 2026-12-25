// smart_levers - the lever arithmetic: raw axis -> lever position -> output per engine
//
// Plain C++ (no X-Plane), so the test tool checks it.
//
//   raw (0..1, as X-Plane reads the axis)
//     -> reversed (the hardware reads backwards: 1 - raw)
//     -> dead zone at both ends (near idle reads 0, near full reads 1)
//     = the lever's position (0..1)
//     = the output for the mapping's engines

#pragma once

#include <array>
#include <vector>

#include "core/SharedInfo.h"
#include "levers/model/Profile.h"

namespace sl::levers {

// The lever's position from the raw axis value.
float Position_cai(float raw, bool reversed, float idleZone, float endZone);
// The position of `lever` from the raw axis value.
float LeverPosition_cai(const profile::Lever& lever, float raw);

// What one kind of lever (e.g. the throttles) gets, per engine (index 0 = engine 1).
struct EngineOutputs {
    std::array<float, info::kMaxEngines> value{};
    std::array<bool, info::kMaxEngines>  mapped{};     // a mapping drives this engine
    std::array<int, info::kMaxEngines>   drivers{};    // how many mappings drive it (more than 1: the last wins)
    bool                                 any = false;
};

// The outputs of every enabled `kind` mapping in `profile`, from the raw axis values (`axes`, the whole
// joystick_axis_values array). Engines past `engines` and levers whose axis is not in `axes` are left out.
// Only the mappings of shift `layer` count (a layer past the profile's layers counts as layer 1).
EngineOutputs Compute_cai(const profile::Profile& profile, profile::Kind kind, const std::vector<float>& axes, int engines,
                          int layer = 1);

// Pickup after a shift: a cockpit lever is written again only once the hardware lever meets its value -
// within kPickupNear of it, or crossing it between two frames - so nothing jumps when the lever changes job.
inline constexpr float kPickupNear = 0.02f;
struct Pickup {
    bool pending = false;       // waiting for the lever to meet the target
    int  side = 0;              // which side of the target the lever was last frame (-1, 0 = not seen yet, +1)
};
// One frame: true when the lever (at `lever`) has picked up the cockpit lever (at `target`); then not pending.
bool PickedUp_cai(Pickup& pickup, float lever, float target);

// Add a lever: finds the axis the user moves. Start with the values now, feed every frame.
class AxisLearner {
public:
    // Starts listening from `values`.
    void Start_cai(const std::vector<float>& values);
    // One frame's values.
    void Feed_cai(const std::vector<float>& values);
    // The axis that moved the most so far (at least `minMove`), or -1.
    int Best_cai(float minMove) const;
    // How far `axis` moved from its start value (the largest distance seen).
    float Moved_cai(int axis) const;
    // True between Start_cai and Stop_cai.
    bool Listening_cai() const { return mListening; }
    // Stops listening.
    void Stop_cai() { mListening = false; }

private:
    std::vector<float> mStart;
    std::vector<float> mMoved;
    bool               mListening = false;
};

} // namespace sl::levers
