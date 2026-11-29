# Smart Levers

An X-Plane 12 plugin that maps one physical lever to one or more X-Plane engine levers: two
hardware throttle levers can fly a four-engine aircraft (Concorde: lever A > engines 1-2,
lever B > engines 3-4), in any engine groups you like.

Version 0.1 (beta). This build drives the **throttles**. Reverse, prop, mixture, other datarefs
(the Dataref finder) and Events come in later builds.

## Install

Unzip into `X-Plane 12/Resources/plugins/`, so you get `Resources/plugins/smart_levers/`.
Open it from **Plugins > Smart Levers > Toggle Window**.

## The steps

1. **Profile** - a named lever setup; any aircraft can use it. Make one (New), then press
   **Activate profile on this aircraft**. The aircraft a profile was used in are only noted, as information;
   on an aircraft it was used in before, it starts by itself.
2. **Levers** - add **every** physical lever you will use: with **+ New lever** picked on the
   left, move one, press **+ Add**, move the next... then **Done: continue to mapping**. A lever used here must **not be bound in X-Plane's
   joystick settings** (set its axis to none, or use an X-Plane profile that does not set the
   throttles) - otherwise X-Plane and Smart Levers fight over the cockpit levers.
   **Detach** takes a lever's axis away but keeps its mappings and events (pick it on the left and
   move a lever to give it an axis again); a detached lever can be deleted.
3. **Mappings** - per lever, switch Throttle on and click the engines it drives (or Split / One
   each / All on this lever). Reversed (the hardware reads backwards), dead zone, Invert (this
   output goes the other way). **Save profile**.
4. **Check live** - each lever's raw value and position, and per engine what is written and
   whether X-Plane keeps it ("held N/s": something else moves it back).

**Pause** (bottom left, or the command `smart_levers/pause_toggle`) gives the levers back to
X-Plane at once.

## Commands

| Command | |
|---|---|
| `smart_levers/toggle_main_window` | show / hide the window |
| `smart_levers/pause_toggle` | pause (levers back to X-Plane) / resume |
| `smart_levers/vr/bring_window_to_me` | VR: bring the window in front of you (opens it when closed) |
| `smart_levers/toggle_text_size` | default / larger text (+1 px) and window (+12 %); also the A / A+ button |

## Files

| File | |
|---|---|
| `smart_levers/profiles/*.json` | one profile each (created when missing). Edit them in the plugin; if by hand, close X-Plane first |
| `smart_levers/smart_levers.ini` | text size and the window size of each (2D and VR), the profile in use, paused, log level |
| `smart_levers/smart_levers.log` | the plugin's log (X-Plane's Log.txt gets only the start line, warnings and errors) |

## Building

See the top of `CMakeLists.txt`. GitHub Actions builds Linux, Windows and macOS (universal) on
tags containing `release`, `beta` or `test`; `tools/sl_profile_test` checks the core.

Designed by Snagar.Dev, coded by Claude.Ai. Free.
