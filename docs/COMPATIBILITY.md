# Smart Levers - how it talks to X-Plane, and what to check

## Throttles (this build)

* `sim/operation/override/override_throttles` = 1 while a profile with a throttle mapping runs;
  the value before is put back when paused, when nothing is mapped, on an aircraft change and when
  the plugin stops.
* Per engine: `sim/flightmodel/engine/ENGN_thro_use` (the override's dataref, per DataRefs.txt)
  and `sim/cockpit2/engine/actuators/throttle_ratio` (the cockpit lever moves with the hardware).
* Engines no mapping drives follow their cockpit lever (`throttle_ratio`), so the override does
  not freeze them.
* "Held N/s" on Check live: the values written last frame were changed by something else.

## The axes

* Read from `sim/joystick/joystick_axis_values[]`; X-Plane's binding of each axis from
  `joystick_axis_assignments[]` (shown as "role N": the names of the numbers are not published).
  **Add a lever > Write the axes to the log** lists them, to match numbers to names.
* An axis bound to the throttle in X-Plane is fine: the throttle override replaces it.

## Not overridable in X-Plane

Prop and mixture levers (and trim wheel, flaps, speed brake) have no lever override: X-Plane keeps
reading a hardware axis bound to them. When those mappings arrive, un-bind the axis in X-Plane
(or use an X-Plane joystick profile without it) and map it only in Smart Levers.

## To check in the first builds

* [ ] Concorde FXP: does it use X-Plane's throttles, or its own datarefs ("held" on Check live)?
* [ ] Unmapped engines keep following the mouse on their cockpit lever while the others are mapped.
* [ ] Reverse with X-Plane's own reverse command while Smart Levers holds the throttles.
* [ ] Window size in 2D and VR (`[window]` in smart_levers.ini), font size in VR.
* [ ] With Shared Cockpit loaded too: the "override was already on" warning.

## Aircraft tested

| Aircraft | Engines | Result |
|---|---|---|
| (none yet) | | |
