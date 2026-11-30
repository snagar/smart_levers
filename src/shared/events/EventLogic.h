// smart_levers - when a lever event fires: the zone, the direction, Once / Repeat / Hold
//
// An event watches one lever's position (0..1). Its zone goes from centre - left to centre + right (both 0: a point). It fires when the
// lever's move in one frame reaches the zone - so a fast move across it, or across a point, still counts -
// moving in its direction: Forward = coming from below the zone, Backward = from above, Either = any.
// (A zone at an end of the travel can only be entered from one side.)
//   Once:   one command on that entry;
//   Repeat: the command on entry, then every repeatS while the lever stays inside;
//   Hold:   command begin on entry, end when the lever leaves the zone.
// The lever must go kHysteresis past the zone's edge to count as having left it, so a lever resting on the edge
// does not fire again and again from sensor noise. The first position seen only sets the state: a lever that
// starts inside a zone does not fire. Plain C++ (no X-Plane): the runner turns the result into command calls.

#pragma once

#include "shared/profile/Profile.h"

namespace sl::events {

inline constexpr float kHysteresis = 0.01f;   // past the zone's edge to count as having left it

// One event's state between frames.
struct EventState {
    bool   seen = false;        // a position was seen (the first one only sets the state)
    bool   inside = false;      // in the zone (with the hysteresis)
    bool   armed = false;       // entered in the event's direction: Repeat / Hold apply
    float  last = 0.0f;         // the position last frame
    double nextRepeat = 0.0;    // Repeat: when the next command is due
};

// What to do this frame.
struct EventStep {
    bool once = false;          // run the command once (Once, and each Repeat)
    bool begin = false;         // Hold: begin the command
    bool end = false;           // Hold: end the command
};

// The lowest and highest position of the zone (clamped to 0..1).
float ZoneLow_cai(const profile::Event& event);
float ZoneHigh_cai(const profile::Event& event);
// True when the zone cannot be entered in the event's direction (Forward at the bottom end, Backward at the top).
bool ZoneUnreachable_cai(const profile::Event& event);
// One frame: `position` of the lever now, `now` in seconds.
EventStep Step_cai(const profile::Event& event, EventState& state, float position, double now);
// Ends what is going on (a Hold held): the step to run, and the state reset.
EventStep Stop_cai(const profile::Event& event, EventState& state);

} // namespace sl::events
