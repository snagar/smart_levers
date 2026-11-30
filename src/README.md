# src - the plugin frame

The files directly in `src/` start the plugin and hold the window; each screen has its own
folder, and code that several screens use is in `shared/`.

| File / folder | What it does |
|---|---|
| `smart_levers.cpp` | X-Plane entry points (`XPlugin*`), menu, commands, flight loop, VR in/out, aircraft loaded |
| `smart_levers.sym` | Linux: exports only the five entry points |
| `PluginWindow` | The main ImgWindow: step strip, the page, status line |
| `PageContext.h` | What every page shares (profiles, settings, axes, throttles, go to a page) |
| `SharedInfo.h` | Fixed values: version, names, window sizes, file names |
| `Globals` | Runtime values: plugin / X-Plane folders, X-Plane version, VR |
| `profiles/` | Step 1: the profiles, Update / Exit update, Donate / About |
| `levers/` | Step 2: Levers - add every physical lever (move it), rename, detach, delete |
| `mappings/` | Step 3: what each lever drives, on which engines |
| `live/` | Step 4: raw axis -> output per engine |
| `events/` | Step 5: lever events - zones on a lever's travel that fire X-Plane commands (Once / Repeat / Hold), the command tree |
| `about/` | The About popup |
| `shared/profile/` | Profile data, the JSON files, the set in memory (core, no X-Plane) |
| `shared/levers/` | Lever arithmetic and the axis learner (core, no X-Plane) |
| `shared/settings/` | smart_levers.ini (core) |
| `shared/log/`, `shared/util/` | Log, helpers (core; from Shared Cockpit) |
| `shared/engine/` | X-Plane side: the axes, the throttle writer |
| `shared/ui/` | Fonts, theme, widgets, step strip, clipboard, links (from Shared Cockpit + new) |
| `shared/xp/` | X-Plane folders and the user aircraft (from Shared Cockpit) |

```
X-Plane -> smart_levers.cpp -> flight loop: Axes -> ThrottleWriter (the profile in use)
                            -> PluginWindow -> ProfilesPage / LeversPage / MappingsPage / LivePage / AboutPopup
                                   all through PageContext -> ProfileSet (profiles/*.json), Settings (smart_levers.ini)
```
