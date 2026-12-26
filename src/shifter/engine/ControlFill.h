// smart_levers - a slot's action filled in from a cockpit control (the values on its ATTR_manip_ line)
//
// Picking a name found in the cockpit also takes how the cockpit uses it:
//   command                                 -> Command, tap
//   command_knob                            -> Command, repeat; the other direction offered for another slot
//   command_switch_up_down / _left_right,
//   command_axis                            -> Command, tap; the other direction offered
//   command_knob2, command_switch_*2        -> Command, tap
//   toggle  <on> <off>                      -> Dataref, cycle on, off (goes on from the value now: a toggle)
//   radio   <value>                         -> Dataref, set value
//   push    <down> <up>                     -> Dataref, hold down, release up
//   delta / wrap <step> <hold> <min> <max>  -> Dataref, step, min, max (wrap: wraps)
//   axis_knob, axis_switch_* <min> <max> <click> <hold> -> Dataref, step click, min, max
//   drag_axis, drag_axis_pix, drag_xy, drag_rotate      -> Dataref, step a tenth of the range, min, max
// A type not in this list (a custom one) gives the name only. Plain C++ (no X-Plane).

#pragma once

#include <cstddef>
#include <string>

#include "core/aircraft/ObjScan.h"
#include "shifter/model/ButtonProfile.h"

namespace sl::shifter {

struct ControlFill {
    bool        filled = false;     // the action's kind and its settings were set
    std::string what;               // for people: "on/off switch: cycle 1, 0"
    std::string partner;            // a two-way control's other command ("" = none)
};

// Fills `action` (kind, press / mode and values; not the name) from `control`'s ref number `ref` (0 or 1).
ControlFill FillFromControl_cai(const aircraft::FoundControl& control, std::size_t ref, Action& action);

} // namespace sl::shifter
