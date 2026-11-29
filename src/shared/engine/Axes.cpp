// smart_levers - the joystick axes as X-Plane sees them

#include "shared/engine/Axes.h"

#include <algorithm>

#include "shared/log/Log.h"

namespace sl::engine {

// Finds the datarefs (once).
void Axes::Find_cai()
{
    if (mFound)
        return;
    mFound = true;
    mValuesRef = XPLMFindDataRef("sim/joystick/joystick_axis_values");
    mAssignRef = XPLMFindDataRef("sim/joystick/joystick_axis_assignments");
    mReverseRef = XPLMFindDataRef("sim/joystick/joystick_axis_reverse");
    if (!mValuesRef)
        LOG_ERROR("sim/joystick/joystick_axis_values is missing: no lever can be read");
    const int count = mValuesRef ? XPLMGetDatavf(mValuesRef, nullptr, 0, 0) : 0;
    LOG_INFO("joystick axes: {} slots; assignments {}, reverse {}", count, mAssignRef ? "yes" : "no", mReverseRef ? "yes" : "no");
}

// Reads the arrays.
void Axes::Refresh_cai()
{
    Find_cai();
    if (!mValuesRef)
        return;
    const int count = std::max(0, XPLMGetDatavf(mValuesRef, nullptr, 0, 0));
    mValues.resize(static_cast<std::size_t>(count));
    if (count > 0)
        XPLMGetDatavf(mValuesRef, mValues.data(), 0, count);
    if (mFrames-- <= 0 || mAssign.size() != mValues.size()) {
        mFrames = 60;
        mAssign.assign(mValues.size(), -1);
        mReverse.assign(mValues.size(), 0);
        if (mAssignRef && count > 0)
            XPLMGetDatavi(mAssignRef, mAssign.data(), 0, count);
        if (mReverseRef && count > 0)
            XPLMGetDatavi(mReverseRef, mReverse.data(), 0, count);
    }
}

// X-Plane's assignment number of `axis`.
int Axes::Assignment_cai(int axis) const
{
    return axis >= 0 && axis < static_cast<int>(mAssign.size()) ? mAssign[static_cast<std::size_t>(axis)] : -1;
}

// X-Plane's reverse setting of `axis`.
bool Axes::XPlaneReversed_cai(int axis) const
{
    return axis >= 0 && axis < static_cast<int>(mReverse.size()) && mReverse[static_cast<std::size_t>(axis)] != 0;
}

// Writes the bound or moved axes to the log.
void Axes::WriteToLog_cai() const
{
    int written = 0;
    for (int i = 0; i < Count_cai(); ++i) {
        const float value = mValues[static_cast<std::size_t>(i)];
        const int role = Assignment_cai(i);
        if (role <= 0 && value == 0.0f)
            continue;
        LOG_INFO("axis {:3}: value {:.3f}, X-Plane role {}, X-Plane reverse {}", i, value, role, XPlaneReversed_cai(i) ? "on" : "off");
        ++written;
    }
    LOG_INFO("{} of {} axes are bound or not at 0 (the rest are left out)", written, Count_cai());
}

} // namespace sl::engine
