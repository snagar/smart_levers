// smart_levers - takes over X-Plane's throttles and writes them from the levers, every frame

#include "shared/engine/ThrottleWriter.h"

#include <algorithm>
#include <cmath>

#include "XPLMProcessing.h"

#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"

namespace sl::engine {

namespace {

constexpr float kHeldTolerance = 2e-3f;   // further off than this from what we wrote: something else moved it

} // namespace

// Makes the prop and mixture writers.
ThrottleWriter::ThrottleWriter()
    : mProp(profile::Kind::Prop, "sim/cockpit2/engine/actuators/prop_ratio"),
      mMixture(profile::Kind::Mixture, "sim/cockpit2/engine/actuators/mixture_ratio")
{
}

// What Check live shows for `kind`.
const WriterStatus& ThrottleWriter::StatusOf_cai(profile::Kind kind) const
{
    return kind == profile::Kind::Prop ? mProp.Status_cai() : kind == profile::Kind::Mixture ? mMixture.Status_cai() : mStatus;
}

ThrottleWriter::~ThrottleWriter()
{
    Release_cai("the writer was removed");
}

// Finds the datarefs (once).
void ThrottleWriter::Find_cai()
{
    if (mFound)
        return;
    mFound = true;
    mOverride = XPLMFindDataRef("sim/operation/override/override_throttles");
    mThrottleUse = XPLMFindDataRef("sim/flightmodel/engine/ENGN_thro_use");
    mThrottleRatio = XPLMFindDataRef("sim/cockpit2/engine/actuators/throttle_ratio");
    mEngines = XPLMFindDataRef("sim/aircraft/engine/acf_num_engines");
    mStatus.available = mOverride && mThrottleUse && mThrottleRatio;
    if (!mStatus.available)
        LOG_ERROR("throttles: a dataref is missing (override_throttles {}, ENGN_thro_use {}, throttle_ratio {}) - throttles are not "
                  "written",
                  mOverride ? "ok" : "missing", mThrottleUse ? "ok" : "missing", mThrottleRatio ? "ok" : "missing");
}

// The engines of the user's aircraft.
int ThrottleWriter::Engines_cai()
{
    Find_cai();
    return std::clamp(mEngines ? XPLMGetDatai(mEngines) : 1, 1, info::kMaxEngines);
}

// Gives the throttles back.
void ThrottleWriter::Release_cai(const char* why)
{
    mProp.Release_cai(why);
    mMixture.Release_cai(why);
    mEvents.Stop_cai(why);
    if (!mStatus.taking)
        return;
    if (mOverride)
        XPLMSetDatai(mOverride, mOverrideBefore);
    mStatus.taking = false;
    mStatus.overrideWasOn = false;
    mWroteLast = false;
    mStatus.mapped.fill(false);
    mStatus.heldPerSecond.fill(0);
    LOG_INFO("throttles given back to X-Plane ({}), override_throttles back to {}", why, mOverrideBefore);
}

// Every frame.
void ThrottleWriter::Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run)
{
    Find_cai();
    const int engines = Engines_cai();
    mStatus.engines = engines;
    mProp.Tick_cai(profile, axes, run, engines);
    mMixture.Tick_cai(profile, axes, run, engines);
    mEvents.Tick_cai(profile, axes, run);
    const levers::EngineOutputs out =
        profile ? levers::Compute_cai(*profile, profile::Kind::Throttle, axes, engines) : levers::EngineOutputs{};
    if (!run || !out.any || !mStatus.available) {
        const char* why = !run ? "paused or not confirmed" : !out.any ? "no throttle mapping on" : "datarefs missing";
        if (mStatus.taking) {                              // the throttles only: the handles decide for themselves
            XPLMSetDatai(mOverride, mOverrideBefore);
            mStatus.taking = false;
            mStatus.overrideWasOn = false;
            mWroteLast = false;
            mStatus.mapped.fill(false);
            mStatus.heldPerSecond.fill(0);
            LOG_INFO("throttles given back to X-Plane ({}), override_throttles back to {}", why, mOverrideBefore);
        }
        return;
    }
    if (!mStatus.taking) {
        mOverrideBefore = XPLMGetDatai(mOverride);
        mStatus.overrideWasOn = mOverrideBefore != 0;
        if (mStatus.overrideWasOn)
            LOG_WARN("override_throttles was already on when Smart Levers took the throttles: another plugin (Shared Cockpit, "
                     "the aircraft's own) may write them too");
        XPLMSetDatai(mOverride, 1);
        mStatus.taking = true;
        mWroteLast = false;
        mHeldCount.fill(0);
        mWindowStart = XPLMGetElapsedTime();
        LOG_INFO("throttles taken over: {} engine(s)", engines);
    }
    std::array<float, info::kMaxEngines> use{}, ratio{};
    XPLMGetDatavf(mThrottleUse, use.data(), 0, engines);
    XPLMGetDatavf(mThrottleRatio, ratio.data(), 0, engines);
    // Something else moved what we wrote last frame?
    if (mWroteLast) {
        for (int i = 0; i < engines; ++i) {
            const std::size_t e = static_cast<std::size_t>(i);
            if (!mStatus.mapped[e])
                continue;
            if (std::fabs(use[e] - mLastUse[e]) > kHeldTolerance || std::fabs(ratio[e] - mLastRatio[e]) > kHeldTolerance)
                ++mHeldCount[e];
        }
    }
    const double now = XPLMGetElapsedTime();
    if (now - mWindowStart >= 1.0) {
        for (std::size_t e = 0; e < mHeldCount.size(); ++e) {
            if (mHeldCount[e] > 0 && mStatus.heldPerSecond[e] == 0)
                LOG_INFO("throttle {}: moved back by something else ({} frames in a second)", e + 1, mHeldCount[e]);
            mStatus.heldPerSecond[e] = mHeldCount[e];
        }
        mHeldCount.fill(0);
        mWindowStart = now;
    }
    // Mapped engines: the lever. The others: their cockpit lever.
    for (int i = 0; i < engines; ++i) {
        const std::size_t e = static_cast<std::size_t>(i);
        mStatus.mapped[e] = out.mapped[e];
        mStatus.drivers[e] = out.drivers[e];
        if (out.mapped[e]) {
            use[e] = out.value[e];
            ratio[e] = out.value[e];
        } else {
            use[e] = ratio[e];
        }
        mStatus.written[e] = use[e];
    }
    for (int i = engines; i < info::kMaxEngines; ++i)
        mStatus.mapped[static_cast<std::size_t>(i)] = false;
    XPLMSetDatavf(mThrottleUse, use.data(), 0, engines);
    // The cockpit levers: only the mapped ones (one call per run of mapped engines).
    for (int i = 0; i < engines;) {
        if (!out.mapped[static_cast<std::size_t>(i)]) {
            ++i;
            continue;
        }
        int j = i;
        while (j < engines && out.mapped[static_cast<std::size_t>(j)])
            ++j;
        XPLMSetDatavf(mThrottleRatio, ratio.data() + i, i, j - i);
        i = j;
    }
    mLastUse = use;
    mLastRatio = ratio;
    mWroteLast = true;
}

} // namespace sl::engine
