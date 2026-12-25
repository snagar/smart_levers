// smart_levers - Button Shifter: the arithmetic of the actions (no X-Plane)

#include "shifter/engine/ActionLogic.h"

#include <algorithm>
#include <cmath>

namespace sl::shifter {

// The next value of a cycle.
double CycleNext_cai(const std::vector<double>& values, int& index, std::optional<double> current)
{
    if (values.empty())
        return 0.0;
    if (current) {
        index = -1;                                        // not in the list: the first value
        for (std::size_t i = 0; i < values.size(); ++i)
            if (std::abs(values[i] - *current) <= 1e-4 * std::max(1.0, std::abs(values[i]))) {
                index = static_cast<int>(i);
                break;
            }
    }
    index = index < 0 || index + 1 >= static_cast<int>(values.size()) ? 0 : index + 1;   // the first press: the first value
    return values[static_cast<std::size_t>(index)];
}

// `current` + `step`, kept in min..max or wrapped.
double StepValue_cai(double current, double step, double min, double max, bool wrap)
{
    if (max < min)
        std::swap(min, max);
    double next = current + step;
    if (wrap && max > min) {
        if (next > max + 1e-9)
            next = min;
        else if (next < min - 1e-9)
            next = max;
    }
    return std::clamp(next, min, max);
}

// The seconds between two repeats.
double RepeatInterval_cai(double heldSeconds)
{
    return heldSeconds > 3.0 ? 0.010 : heldSeconds > 1.0 ? 0.050 : 0.250;
}

} // namespace sl::shifter
