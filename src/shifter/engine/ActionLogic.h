// smart_levers - Button Shifter: the arithmetic of the actions (no X-Plane)
//
// Cycle: each press takes the next value, starting with the FIRST one (the old plugin skipped it).
// Step: + step (a negative step goes down), kept inside min..max, or wrapped round when asked.
// Repeat: while a button is held, the command runs again every 250 ms, then 50 ms after 1 s, 10 ms after 3 s.

#pragma once

#include <vector>

namespace sl::shifter {

// The next value of a cycle; `index` is where it was (-1 before the first press) and becomes where it is now.
double CycleNext_cai(const std::vector<double>& values, int& index);
// `current` + `step`, kept in min..max or wrapped round (`wrap`).
double StepValue_cai(double current, double step, double min, double max, bool wrap);
// While held for `heldSeconds`: the seconds between two repeats.
double RepeatInterval_cai(double heldSeconds);

} // namespace sl::shifter
