// smart_levers - a slot's action filled in from a cockpit control

#include "shifter/engine/ControlFill.h"

#include <algorithm>
#include <cmath>

#include "fmt/format.h"

#include "core/util/Utils.h"

namespace sl::shifter {

namespace {

// Parameter `i` (0 = the cursor) as a number; false when missing or not a number.
bool Number_cai(const aircraft::FoundControl& control, std::size_t i, double& value)
{
    return i < control.params.size() && Utils::ParseFloat_cai(control.params[i], value);
}

// Step from `a` to `b`: a tenth of the range (1 for a small whole-number range).
void RangeStep_cai(double a, double b, Action& action)
{
    action.min = std::min(a, b);
    action.max = std::max(a, b);
    const double range = action.max - action.min;
    const bool whole = std::floor(action.min) == action.min && std::floor(action.max) == action.max;
    action.step = whole && range <= 10.0 ? 1.0 : range / 10.0;
    if (action.step == 0.0)
        action.step = 1.0;
    action.wrap = false;
}

} // namespace

// Fills an action from a cockpit control.
ControlFill FillFromControl_cai(const aircraft::FoundControl& control, std::size_t ref, Action& action)
{
    ControlFill fill;
    const std::string& t = control.type;
    if (control.category == aircraft::Category::Command) {
        action.kind = ActionKind::Command;
        const bool pair = control.refs.size() == 2 && (t == "command_knob" || t == "command_switch_up_down"
                                                       || t == "command_switch_left_right" || t == "command_axis");
        action.press = t == "command_knob" ? Press::Repeat : Press::Tap;
        if (pair)
            fill.partner = control.refs[ref == 0 ? 1 : 0];
        fill.filled = true;
        fill.what = t == "command_knob" ? "cockpit knob: repeat while held" : "cockpit button: tap";
        return fill;
    }
    if (control.category != aircraft::Category::Dataref)
        return fill;
    action.kind = ActionKind::Dataref;
    double a = 0.0, b = 0.0, c = 0.0, d = 0.0;
    if (t == "toggle" && Number_cai(control, 1, a) && Number_cai(control, 2, b)) {
        action.mode = DrefMode::Cycle;
        action.values = {a, b};
        fill.what = fmt::format("on/off switch: cycle {:g}, {:g}", a, b);
    } else if (t == "radio" && Number_cai(control, 1, a)) {
        action.mode = DrefMode::Set;
        action.values = {a};
        fill.what = fmt::format("switch position: set {:g}", a);
    } else if (t == "push" && Number_cai(control, 1, a) && Number_cai(control, 2, b)) {
        action.mode = DrefMode::Hold;
        action.values = {a, b};
        fill.what = fmt::format("push button: {:g} while held, {:g} on release", a, b);
    } else if ((t == "delta" || t == "wrap") && Number_cai(control, 1, a) && Number_cai(control, 3, c) && Number_cai(control, 4, d)) {
        action.mode = DrefMode::Step;
        action.step = a == 0.0 ? 1.0 : a;
        action.min = std::min(c, d);
        action.max = std::max(c, d);
        action.wrap = t == "wrap";
        fill.what = fmt::format("{}: step {:g} in {:g}..{:g}", t == "wrap" ? "knob (wraps)" : "knob", action.step, action.min, action.max);
    } else if ((t == "axis_knob" || t == "axis_switch_up_down" || t == "axis_switch_left_right") && Number_cai(control, 1, a)
               && Number_cai(control, 2, b) && Number_cai(control, 3, c)) {
        action.mode = DrefMode::Step;
        action.min = std::min(a, b);
        action.max = std::max(a, b);
        action.step = c == 0.0 ? 1.0 : std::abs(c);
        action.wrap = false;
        fill.what = fmt::format("knob: step {:g} in {:g}..{:g}", action.step, action.min, action.max);
    } else if ((t == "drag_axis" && Number_cai(control, 4, a) && Number_cai(control, 5, b))
               || (t == "drag_axis_pix" && Number_cai(control, 4, a) && Number_cai(control, 5, b))
               || (t == "drag_xy" && Number_cai(control, ref == 0 ? 3 : 5, a) && Number_cai(control, ref == 0 ? 4 : 6, b))
               || (t == "drag_rotate" && Number_cai(control, ref == 0 ? 10 : 12, a) && Number_cai(control, ref == 0 ? 11 : 13, b))) {
        action.mode = DrefMode::Step;
        RangeStep_cai(a, b, action);
        fill.what = fmt::format("lever: step {:g} in {:g}..{:g} (adjust the step)", action.step, action.min, action.max);
    } else {
        return fill;                                       // a custom type, or values that are not numbers: the name only
    }
    fill.filled = true;
    return fill;
}

} // namespace sl::shifter
