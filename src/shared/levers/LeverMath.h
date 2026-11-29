// smart_levers - the lever arithmetic: raw axis -> lever position -> output per engine
//
// Plain C++ (no X-Plane), so the test tool checks it.
//
//   raw (0..1, as X-Plane reads the axis)
//     -> reversed (the hardware reads backwards: 1 - raw)
//     -> dead zone at both ends (near idle reads 0, near full reads 1)
//     = the lever's position (0..1)
//     -> invert (this one output goes the other way: 1 - position)
//     = the output for the mapping's engines

#pragma once

#include <array>
#include <vector>

#include "SharedInfo.h"
#include "shared/profile/Profile.h"

namespace sl::levers {

// The lever's position from the raw axis value.
float Position_cai(float raw, bool reversed, float deadZone);
// A mapping's output from the lever's position.
float Output_cai(float position, bool invert);

// What one kind of lever (e.g. the throttles) gets, per engine (index 0 = engine 1).
struct EngineOutputs {
    std::array<float, info::kMaxEngines> value{};
    std::array<bool, info::kMaxEngines>  mapped{};     // a mapping drives this engine
    std::array<int, info::kMaxEngines>   drivers{};    // how many mappings drive it (more than 1: the last wins)
    bool                                 any = false;
};

// The outputs of every enabled `kind` mapping in `profile`, from the raw axis values (`axes`, the whole
// joystick_axis_values array). Engines past `engines` and levers whose axis is not in `axes` are left out.
EngineOutputs Compute_cai(const profile::Profile& profile, profile::Kind kind, const std::vector<float>& axes, int engines);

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
