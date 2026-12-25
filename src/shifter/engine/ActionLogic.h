// smart_levers - Button Shifter: the arithmetic of the actions (no X-Plane)
//
// Cycle: each press takes the value after the dataref's value now when that is one of the list (so a two-value
// list is a true toggle), else the FIRST one (the old plugin skipped it).
// Step: + step (a negative step goes down), kept inside min..max, or wrapped round when asked.
// Repeat: while a button is held, the command runs again every 250 ms, then 50 ms after 1 s, 10 ms after 3 s.

#pragma once

#include <optional>
#include <vector>

namespace sl::shifter {

// The next value of a cycle; `index` is where it was (-1 before the first press) and becomes where it is now.
// With `current` (the dataref's value now): the value after it when it is in the list, else the first.
double CycleNext_cai(const std::vector<double>& values, int& index, std::optional<double> current = std::nullopt);
// `current` + `step`, kept in min..max or wrapped round (`wrap`).
double StepValue_cai(double current, double step, double min, double max, bool wrap);
// While held for `heldSeconds`: the seconds between two repeats.
double RepeatInterval_cai(double heldSeconds);

} // namespace sl::shifter
