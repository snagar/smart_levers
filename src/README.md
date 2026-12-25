# src - the code, in three parts

Since 0.2 the code is split so that each part can be reviewed on its own:

| Folder | What it holds |
|---|---|
| `app/` | The plugin frame: X-Plane entry points, the main window, About, the pickup overlay |
| `core/` | Shared by every part: fixed values, runtime values, log, settings, UI, helpers, X-Plane folders, the command list |
| `levers/` | Smart Levers: the profiles (`model/`), what runs every frame (`engine/`), the screens (`pages/`) |
| `shifter/` | Button Shifter (coming): `model/`, `engine/`, `pages/` |

Includes are written from `src/`, e.g. `#include "levers/engine/ThrottleWriter.h"`.

## app/

| File / folder | What it does |
|---|---|
| `smart_levers.cpp` | X-Plane entry points (`XPlugin*`), menu, commands (incl. shift), flight loop, VR in/out, aircraft loaded |
| `smart_levers.sym` | Linux: exports only the five entry points |
| `PluginWindow` | The main ImgWindow: step strip, the page, status line |
| `PageContext.h` | What every page shares (profiles, settings, axes, throttles, go to a page) |
| `about/` | The About popup |
| `overlay/` | The pickup helper: a small window after a shift |

## core/

| File / folder | What it does |
|---|---|
| `SharedInfo.h` | Fixed values: version, names, window sizes, file and folder names |
| `Globals` | Runtime values: plugin / X-Plane folders, X-Plane version, VR; the profile folders |
| `commands/` | X-Plane's Commands.txt as a filtered tree (no X-Plane calls) |
| `log/`, `util/` | Log, helpers (from Shared Cockpit) |
| `settings/` | smart_levers.ini |
| `ui/` | Fonts, theme, widgets, step strip, clipboard, links |
| `xp/` | X-Plane folders and the user aircraft (from Shared Cockpit) |

## levers/

| Folder | What it does |
|---|---|
| `model/` | Profile data, the JSON files, the set in memory (no X-Plane) |
| `engine/` | Lever arithmetic, pickup, the shift layer, event logic (no X-Plane); the axes, the throttle / handle writers, the event runner (X-Plane) |
| `pages/profiles/` | Step 1: the profiles, Activate / Release / Update |
| `pages/levers/` | Step 2: add every physical lever, rename, detach, delete, dead zones |
| `pages/mappings/` | Step 3: what each lever drives, per shift layer |
| `pages/live/` | Step 4: Check live |
| `pages/events/` | Step 5: lever events and the command tree |

```
X-Plane -> app/smart_levers.cpp -> flight loop: Axes -> ThrottleWriter (+ HandleWriters, EventRunner, Shift)
                                -> PluginWindow -> levers/pages/* (through PageContext)
                                -> PickupOverlay
           profiles: <plugin>/profiles/levers/*.json   settings: <plugin>/smart_levers.ini
```
