// smart_levers - the joystick axes as X-Plane sees them
//
//   sim/joystick/joystick_axis_values[]       0..1 per axis, all devices in one array (read only)
//   sim/joystick/joystick_axis_assignments[]  what X-Plane binds each axis to (an enum, a number)
//   sim/joystick/joystick_axis_reverse[]      X-Plane's own "reverse" setting for the axis
//
// The names of the assignment numbers are not in the SDK or DataRefs.txt: the screens show the
// number ("role 4"); "Write the axes to the log" lets us map the numbers to roles in a test.
// Read once per frame on X-Plane's thread (Refresh_cai), then read by the screens and the writer.

#pragma once

#include <string>
#include <vector>

#include "XPLMDataAccess.h"

namespace sl::engine {

class Axes {
public:
    // Reads the arrays (finds the datarefs the first time).
    void Refresh_cai();
    // The values (0..1), one per axis.
    const std::vector<float>& Values_cai() const { return mValues; }
    // X-Plane's assignment number of `axis` (0 = none), -1 when unknown.
    int Assignment_cai(int axis) const;
    // X-Plane's reverse setting of `axis`.
    bool XPlaneReversed_cai(int axis) const;
    // How many axes there are.
    int Count_cai() const { return static_cast<int>(mValues.size()); }
    // False when the datarefs are missing.
    bool Available_cai() const { return mValuesRef != nullptr; }
    // Writes every axis that is bound or not resting at 0 to the plugin log (for mapping the role numbers).
    void WriteToLog_cai() const;

private:
    // Finds the datarefs (once).
    void Find_cai();

    bool               mFound = false;
    XPLMDataRef        mValuesRef = nullptr;
    XPLMDataRef        mAssignRef = nullptr;
    XPLMDataRef        mReverseRef = nullptr;
    std::vector<float> mValues;
    std::vector<int>   mAssign;
    std::vector<int>   mReverse;
    int                mFrames = 0;     // assignments are read once a second
};

} // namespace sl::engine
