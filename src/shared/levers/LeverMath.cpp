// smart_levers - the lever arithmetic: raw axis -> lever position -> output per engine

#include "shared/levers/LeverMath.h"

#include <algorithm>
#include <cmath>

namespace sl::levers {

// The lever's position: reversed, then the idle and end dead zones.
float Position_cai(float raw, bool reversed, float idleZone, float endZone)
{
    float v = std::clamp(raw, 0.0f, 1.0f);
    if (reversed)
        v = 1.0f - v;
    const float idle = std::clamp(idleZone, 0.0f, 0.2f), end = std::clamp(endZone, 0.0f, 0.2f);
    v = (v - idle) / (1.0f - idle - end);
    return std::clamp(v, 0.0f, 1.0f);
}

// The position of `lever` from the raw axis value.
float LeverPosition_cai(const profile::Lever& lever, float raw)
{
    return Position_cai(raw, lever.reversed, lever.idleZone, lever.endZone);
}

// The outputs of every enabled `kind` mapping, per engine.
EngineOutputs Compute_cai(const profile::Profile& profile, profile::Kind kind, const std::vector<float>& axes, int engines)
{
    EngineOutputs out;
    const int count = std::clamp(engines, 0, info::kMaxEngines);
    for (const profile::Lever& lever : profile.levers) {
        if (lever.axis < 0 || lever.axis >= static_cast<int>(axes.size()))
            continue;
        const float position = LeverPosition_cai(lever, axes[static_cast<std::size_t>(lever.axis)]);
        for (const profile::Mapping& mapping : lever.mappings) {
            if (!mapping.enabled || mapping.kind != kind)
                continue;
            const float value = position;
            for (int engine : mapping.engines) {
                if (engine < 1 || engine > count)
                    continue;
                const std::size_t i = static_cast<std::size_t>(engine - 1);
                out.value[i] = value;
                out.mapped[i] = true;
                ++out.drivers[i];
                out.any = true;
            }
        }
    }
    return out;
}

// Starts listening.
void AxisLearner::Start_cai(const std::vector<float>& values)
{
    mStart = values;
    mMoved.assign(values.size(), 0.0f);
    mListening = true;
}

// One frame's values: the largest distance from the start, per axis.
void AxisLearner::Feed_cai(const std::vector<float>& values)
{
    if (!mListening)
        return;
    if (values.size() != mStart.size()) {
        Start_cai(values);                                 // devices changed: start again
        return;
    }
    for (std::size_t i = 0; i < values.size(); ++i)
        mMoved[i] = std::max(mMoved[i], std::fabs(values[i] - mStart[i]));
}

// The axis that moved most.
int AxisLearner::Best_cai(float minMove) const
{
    int best = -1;
    float most = minMove;
    for (std::size_t i = 0; i < mMoved.size(); ++i) {
        if (mMoved[i] >= most) {
            most = mMoved[i];
            best = static_cast<int>(i);
        }
    }
    return best;
}

// How far `axis` moved.
float AxisLearner::Moved_cai(int axis) const
{
    return axis >= 0 && axis < static_cast<int>(mMoved.size()) ? mMoved[static_cast<std::size_t>(axis)] : 0.0f;
}

} // namespace sl::levers
