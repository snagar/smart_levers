# src - the code, in three parts

Since 0.2 the code is split so that each part can be reviewed on its own:

| Folder | What it holds |
|---|---|
| `app/` | The plugin frame: X-Plane entry points, the main window, About, the pickup overlay |
| `core/` | Shared by every part: fixed values, runtime values, log, settings, UI, helpers, X-Plane folders, the command list |
| `levers/` | Smart Levers: the profiles (`model/`), what runs every frame (`engine/`), the screens (`pages/`) |
| `shifter/` | Button Shifter: the button profiles (`model/`), the slot commands and actions (`engine/`), the screens (`pages/`) |

Includes are written from `src/`, e.g. `#include "levers/engine/ThrottleWriter.h"`.

## app/

| File / folder | What it does |
|---|---|
| `smart_levers.cpp` | X-Plane entry points (`XPlugin*`), menu, commands (incl. shift), flight loop, VR in/out, aircraft loaded |
| `smart_levers.sym` | Linux: exports only the five entry points |
| `PluginWindow` | The main ImgWindow: step strip, the page, status line |
| `PageContext.h` | What every page shares (profiles, settings, axes, throttles, go to a page) |
| `home/` | Home: the two tiles (Smart Levers, Button Shifter), Donate, About |
| `about/` | The About popup |
| `overlay/` | The pickup helper: a small window after a shift |

## core/

| File / folder | What it does |
|---|---|
| `SharedInfo.h` | Fixed values: version, names, window sizes, file and folder names |
| `Globals` | Runtime values: plugin / X-Plane folders, X-Plane version, VR; the profile folders |
| `commands/` | X-Plane's Commands.txt and DataRefs.txt (`CommandList`), read once (`XPlaneLists`); the lookup list - X-Plane's and the cockpit's names, ranked search (`Lookup`, no X-Plane calls), drawn as the finder card with favourites and recent (`NameFinder`) and X-Plane's tree (`NameTree`); shared by Events and Sets |
| `aircraft/` | The loaded aircraft's cockpit: switch types (`ManipTypes`, data/sl_manip_types.ini), the .acf's objects and their `ATTR_manip_` lines (`ObjScan`), read in a thread (`Scanner`, `StopThread`), cached in <plugin>/cache (`CockpitCache`), held for the pages (`Cockpit`). From Shared Cockpit; no X-Plane calls |
| `log/`, `util/` | Log, helpers (from Shared Cockpit) |
| `settings/` | smart_levers.ini (incl. `[buttons]`: the button profile in use, the default, per aircraft) |
| `shift/` | `Shift`: the current layer / set, next / previous / hold (no X-Plane); used by levers and Button Shifter |
| `ui/` | Fonts, theme, widgets, step strip, clipboard, links |
| `xp/` | X-Plane folders and the user aircraft (from Shared Cockpit) |

## levers/

| Folder | What it does |
|---|---|
| `model/` | Profile data, the JSON files, the set in memory (no X-Plane) |
| `engine/` | Lever arithmetic, pickup, event logic (no X-Plane); the axes, the throttle / handle writers, the event runner (X-Plane) |
| `pages/profiles/` | Step 1: the profiles, Activate / Release / Update |
| `pages/levers/` | Step 2: add every physical lever, rename, detach, delete, dead zones |
| `pages/mappings/` | Step 3: what each lever drives, per shift layer |
| `pages/live/` | Step 4: Check live |
| `pages/events/` | Step 5: lever events and the command tree |

## shifter/

| Folder | What it does |
|---|---|
| `model/` | `ButtonProfile` (up to 20 sets x 16 slots, each a command / dataref / nothing), `ButtonStore` (JSON), `ButtonProfileSet` (the profiles in memory, in use, default, per aircraft) - no X-Plane |
| `engine/` | `ActionLogic` (cycle, step, repeat timing - no X-Plane); `ControlFill` (a slot's action from a cockpit control's line - no X-Plane); `ButtonRunner` (smart_levers/button/01..16, smart_levers/set/..., dataref smart_levers/set/current, runs the actions) |
| `pages/` | Step 1 `ButtonProfilesPage` (profiles, in use, for this aircraft, default), step 2 `ButtonSetsPage` (sets, slots, the slot editor), step 3 `ButtonTestPage` (Find my button) |

```
X-Plane -> app/smart_levers.cpp -> flight loop: Axes -> ThrottleWriter (+ HandleWriters, EventRunner, Shift)
                                -> PluginWindow -> levers/pages/* (through PageContext)
                                -> PickupOverlay
                                -> ButtonRunner (slot / set commands; Tick for repeat)
           profiles: <plugin>/profiles/levers/*.json, profiles/buttons/*.json   settings: <plugin>/smart_levers.ini
```
