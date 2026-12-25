// smart_levers - writes a cockpit handle (prop or mixture) from the levers, every frame
//
// X-Plane has no override for the prop lever, and the mixture override bypasses the handle logic, so
// these are written like a hardware lever would: the handle ratio itself
// (sim/cockpit2/engine/actuators/prop_ratio or mixture_ratio), only for the engines a lever drives.
// The other engines are left alone. The axis must not be bound in X-Plane, or X-Plane writes it too.
// "Held": the value written last frame is read back; when something else moved it, it is counted.

#pragma once

#include <array>
#include <vector>

#include "XPLMDataAccess.h"

#include "core/SharedInfo.h"
#include "levers/engine/WriterStatus.h"
#include "levers/engine/LeverMath.h"
#include "levers/model/Profile.h"

namespace sl::engine {

class HandleWriter {
public:
    // `kind`: Prop or Mixture; `dataref`: the handle's ratio array.
    HandleWriter(profile::Kind kind, const char* dataref);

    // Every frame: writes the handles of `kind` from `profile` when `run`.
    // Only the mappings of shift `layer`; after a shift, pickup (when the profile asks for it).
    void Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run, int engines, int layer);
    // Stops writing (nothing to give back: there is no override). `why` goes to the log.
    void Release_cai(const char* why);
    // Prop: how the aircraft's prop lever works now (see WriterStatus::propMode).
    int PropMode_cai() const { return mStatus.propMode; }
    // What Check live shows.
    const WriterStatus& Status_cai() const { return mStatus; }

private:
    profile::Kind                        mKind;
    const char*                          mName;
    XPLMDataRef                          mRatio = nullptr;
    // Prop only: a constant-speed prop's handle is the requested RPM - X-Plane recalculates prop_ratio from
    // it every frame, so it is written too (from the aircraft's governor range).
    XPLMDataRef                          mRpm = nullptr;         // sim/cockpit2/engine/actuators/prop_rotation_speed_rad_sec
    XPLMDataRef                          mRpmMin = nullptr;      // sim/aircraft/controls/acf_RSC_mingov_prp
    XPLMDataRef                          mRpmMax = nullptr;      // sim/aircraft/controls/acf_RSC_redline_prp
    // Manual-pitch props: the handle is the blade angle, across the aircraft's pitch range.
    XPLMDataRef                          mAngle = nullptr;       // sim/cockpit2/engine/actuators/prop_angle_degrees
    XPLMDataRef                          mPitchMin = nullptr;    // sim/aircraft/prop/acf_min_pitch
    XPLMDataRef                          mPitchMax = nullptr;    // sim/aircraft/prop/acf_max_pitch
    XPLMDataRef                          mPropType = nullptr;    // sim/aircraft/prop/acf_prop_type (logged, to learn its values)
    // Prop only: works out how this aircraft's prop lever works (constant speed / manual pitch / fixed).
    void DetectProp_cai();
    WriterStatus                         mStatus;
    std::array<float, info::kMaxEngines> mLast{};
    bool                                 mWroteLast = false;
    std::array<int, info::kMaxEngines>   mHeldCount{};
    double                               mWindowStart = 0.0;
    int                                  mLayer = 0;             // the layer written last frame (0: none yet)
    std::array<levers::Pickup, info::kMaxEngines> mPickup{};
};

} // namespace sl::engine
