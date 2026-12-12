// smart_levers - writes a cockpit handle (prop or mixture) from the levers, every frame

#include "shared/engine/HandleWriter.h"

#include <algorithm>
#include <cmath>

#include "XPLMProcessing.h"

#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"

namespace sl::engine {

namespace {

constexpr float kHeldTolerance = 2e-3f;   // further off than this from what we wrote: something else moved it

} // namespace

// Finds the handle's dataref.
HandleWriter::HandleWriter(profile::Kind kind, const char* dataref) : mKind(kind), mName(profile::KindName_cai(kind))
{
    mRatio = XPLMFindDataRef(dataref);
    if (kind == profile::Kind::Prop) {
        mRpm = XPLMFindDataRef("sim/cockpit2/engine/actuators/prop_rotation_speed_rad_sec");
        mRpmMin = XPLMFindDataRef("sim/aircraft/controls/acf_RSC_mingov_prp");
        mRpmMax = XPLMFindDataRef("sim/aircraft/controls/acf_RSC_redline_prp");
    }
    mStatus.available = mRatio != nullptr;
    if (!mRatio)
        LOG_ERROR("{}: {} is missing - not written", mName, dataref);
}

// Stops writing.
void HandleWriter::Release_cai(const char* why)
{
    if (!mStatus.taking)
        return;
    mStatus.taking = false;
    mWroteLast = false;
    mStatus.mapped.fill(false);
    mStatus.pending.fill(false);
    mStatus.heldPerSecond.fill(0);
    mLayer = 0;                                         // taken again later: no pickup on that first frame
    mPickup.fill(levers::Pickup{});
    LOG_INFO("{} handles no longer written ({})", mName, why);
}

// Every frame.
void HandleWriter::Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run, int engines, int layer)
{
    mStatus.engines = engines;
    mStatus.layer = layer;
    const levers::EngineOutputs out = profile ? levers::Compute_cai(*profile, mKind, axes, engines, layer) : levers::EngineOutputs{};
    // Driven in another layer: the handle stays where it was left (it is simply not written).
    mStatus.frozen.fill(false);
    if (profile)
        for (int other = 1; other <= profile->layers; ++other)
            if (other != layer) {
                const levers::EngineOutputs o = levers::Compute_cai(*profile, mKind, axes, engines, other);
                for (int i = 0; i < engines; ++i)
                    mStatus.frozen[static_cast<std::size_t>(i)] = mStatus.frozen[static_cast<std::size_t>(i)] || (o.mapped[static_cast<std::size_t>(i)] && !out.mapped[static_cast<std::size_t>(i)]);
            }
    // A shift: every handle waits for its lever (pickup), unless the profile jumps at once.
    if (layer != mLayer) {
        if (mLayer != 0 && profile && profile->pickup)
            for (levers::Pickup& p : mPickup)
                p = levers::Pickup{true, 0};
        mLayer = layer;
    }
    if (!run || !out.any || !mStatus.available) {
        Release_cai(!run ? "paused or not confirmed" : !out.any ? "no mapping on" : "dataref missing");
        return;
    }
    if (!mStatus.taking) {
        mStatus.taking = true;
        mWroteLast = false;
        mHeldCount.fill(0);
        mWindowStart = XPLMGetElapsedTime();
        LOG_INFO("{} handles written from the levers", mName);
    }
    std::array<float, info::kMaxEngines> ratio{};
    XPLMGetDatavf(mRatio, ratio.data(), 0, engines);
    // A constant-speed prop: the handle is the requested RPM. X-Plane recalculates prop_ratio from it in its own way,
    // so the handle's position is read from the RPM (over the governor range), with a 1 % tolerance.
    float tolerance = kHeldTolerance;
    if (mRpm && mRpmMin && mRpmMax) {
        const float lo = XPLMGetDataf(mRpmMin), hi = XPLMGetDataf(mRpmMax);
        if (lo > 0.0f && hi > lo) {
            std::array<float, info::kMaxEngines> rpm{};
            XPLMGetDatavf(mRpm, rpm.data(), 0, engines);
            for (int i = 0; i < engines; ++i)
                ratio[static_cast<std::size_t>(i)] = std::clamp((rpm[static_cast<std::size_t>(i)] - lo) / (hi - lo), 0.0f, 1.0f);
            tolerance = 0.01f;
        }
    }
    // Something else moved what we wrote last frame?
    if (mWroteLast)
        for (int i = 0; i < engines; ++i) {
            const std::size_t e = static_cast<std::size_t>(i);
            if (mStatus.mapped[e] && std::fabs(ratio[e] - mLast[e]) > tolerance)
                ++mHeldCount[e];
        }
    const double now = XPLMGetElapsedTime();
    if (now - mWindowStart >= 1.0) {
        for (std::size_t e = 0; e < mHeldCount.size(); ++e) {
            if (mHeldCount[e] > 0 && mStatus.heldPerSecond[e] == 0)
                LOG_INFO("{} {}: moved back by something else ({} frames in a second)", mName, e + 1, mHeldCount[e]);
            mStatus.heldPerSecond[e] = mHeldCount[e];
        }
        mHeldCount.fill(0);
        mWindowStart = now;
    }
    for (int i = 0; i < info::kMaxEngines; ++i) {
        const std::size_t e = static_cast<std::size_t>(i);
        mStatus.mapped[e] = i < engines && out.mapped[e];
        mStatus.drivers[e] = i < engines ? out.drivers[e] : 0;
        mStatus.pending[e] = false;
        if (mStatus.mapped[e]) {
            // Pickup: the handle stays until the lever meets it.
            if (levers::PickedUp_cai(mPickup[e], out.value[e], ratio[e])) {
                ratio[e] = out.value[e];
            } else {
                mStatus.pending[e] = true;
                mStatus.target[e] = ratio[e];
                mStatus.mapped[e] = false;               // not written this frame
            }
        }
        mStatus.written[e] = ratio[e];
    }
    // Only the mapped engines (one call per run of them).
    for (int i = 0; i < engines;) {
        if (!mStatus.mapped[static_cast<std::size_t>(i)]) {
            ++i;
            continue;
        }
        int j = i;
        while (j < engines && mStatus.mapped[static_cast<std::size_t>(j)])
            ++j;
        XPLMSetDatavf(mRatio, ratio.data() + i, i, j - i);
        // Constant-speed prop: the requested RPM too, across the governor's range (min .. redline).
        if (mRpm && mRpmMin && mRpmMax) {
            const float lo = XPLMGetDataf(mRpmMin), hi = XPLMGetDataf(mRpmMax);
            if (lo > 0.0f && hi > lo) {
                std::array<float, info::kMaxEngines> rpm{};
                for (int k = i; k < j; ++k)
                    rpm[static_cast<std::size_t>(k)] = lo + ratio[static_cast<std::size_t>(k)] * (hi - lo);
                XPLMSetDatavf(mRpm, rpm.data() + i, i, j - i);
            }
        }
        i = j;
    }
    mLast = ratio;
    mWroteLast = true;
}

} // namespace sl::engine
