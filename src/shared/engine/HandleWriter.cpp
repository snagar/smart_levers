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
    mStatus.heldPerSecond.fill(0);
    LOG_INFO("{} handles no longer written ({})", mName, why);
}

// Every frame.
void HandleWriter::Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run, int engines)
{
    mStatus.engines = engines;
    const levers::EngineOutputs out = profile ? levers::Compute_cai(*profile, mKind, axes, engines) : levers::EngineOutputs{};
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
    // Something else moved what we wrote last frame?
    if (mWroteLast)
        for (int i = 0; i < engines; ++i) {
            const std::size_t e = static_cast<std::size_t>(i);
            if (mStatus.mapped[e] && std::fabs(ratio[e] - mLast[e]) > kHeldTolerance)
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
        if (mStatus.mapped[e])
            ratio[e] = out.value[e];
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
        i = j;
    }
    mLast = ratio;
    mWroteLast = true;
}

} // namespace sl::engine
