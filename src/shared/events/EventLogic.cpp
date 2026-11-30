// smart_levers - when a lever event fires: the zone, the direction, Once / Repeat / Hold

#include "shared/events/EventLogic.h"

#include <algorithm>

namespace sl::events {

// The lowest position of the zone.
float ZoneLow_cai(const profile::Event& event)
{
    return std::clamp(event.centre - event.left, 0.0f, 1.0f);
}

// The highest position of the zone.
float ZoneHigh_cai(const profile::Event& event)
{
    return std::clamp(event.centre + event.right, 0.0f, 1.0f);
}

// True when the zone cannot be entered in the event's direction.
bool ZoneUnreachable_cai(const profile::Event& event)
{
    return (event.direction == profile::Direction::Forward && ZoneLow_cai(event) <= 0.0f)
           || (event.direction == profile::Direction::Backward && ZoneHigh_cai(event) >= 1.0f);
}

// One frame.
EventStep Step_cai(const profile::Event& event, EventState& state, float position, double now)
{
    EventStep step;
    const float low = ZoneLow_cai(event), high = ZoneHigh_cai(event);
    const bool inZone = position >= low && position <= high;
    if (!state.seen) {                                   // the first position: no firing
        state.seen = true;
        state.inside = inZone;
        state.armed = false;
        state.last = position;
        return step;
    }
    const float from = std::min(state.last, position), to = std::max(state.last, position);
    const bool crossed = !state.inside && to >= low && from <= high;   // this frame's move touches the zone (a point too)
    if (crossed) {
        // Entered: from below (forward) or from above (backward)?
        const bool fromBelow = state.last < low;
        const bool fromAbove = state.last > high;
        const bool match = event.direction == profile::Direction::Either
                           || (event.direction == profile::Direction::Forward && fromBelow)
                           || (event.direction == profile::Direction::Backward && fromAbove);
        state.inside = true;
        state.armed = match;
        if (match) {
            if (event.mode == profile::FireMode::Hold)
                step.begin = true;
            else
                step.once = true;
            state.nextRepeat = now + std::max(0.05f, event.repeatS);
        }
        // Moved right across it in one frame: left again at once.
        if (position < low - kHysteresis || position > high + kHysteresis) {
            if (state.armed && event.mode == profile::FireMode::Hold)
                step.end = true;
            state.inside = false;
            state.armed = false;
        }
    } else if (state.inside && (position < low - kHysteresis || position > high + kHysteresis)) {
        // Left (past the hysteresis).
        if (state.armed && event.mode == profile::FireMode::Hold)
            step.end = true;
        state.inside = false;
        state.armed = false;
    } else if (state.inside && state.armed && event.mode == profile::FireMode::Repeat && now >= state.nextRepeat) {
        step.once = true;
        state.nextRepeat = now + std::max(0.05f, event.repeatS);
    }
    state.last = position;
    return step;
}

// Ends what is going on.
EventStep Stop_cai(const profile::Event& event, EventState& state)
{
    EventStep step;
    if (state.inside && state.armed && event.mode == profile::FireMode::Hold)
        step.end = true;
    state = EventState{};
    return step;
}

} // namespace sl::events
