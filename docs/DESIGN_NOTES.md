# Smart Levers - design notes (agreed, not built yet)

## Mappings screen (to build after the Levers screen is settled)

* Window default 646 x 410 (+10 %), still overridable in smart_levers.ini.
* Static header (does not scroll): lever name, axis, Reversed, **Idle zone** and **End zone**
  (separate values, replacing the one dead zone), "Position now" bar on its own labelled line,
  and the X-Plane binding warning.
* "Engine groups, all levers" above Drives. Each button's label previews its result with the
  levers and engines there are now: "A: 1-2  B: 3-4", "A: 1  B: 2", "Lever A: all 4".
* Body: an ImGui child from under the header down to the bottom buttons. "Drives" is an always-open
  list (VR: no dropdown) of Throttle / Reverse / Prop / Mixture, a tick on the kinds that are on;
  the picked kind's settings beside it: switch, engines, target, Invert.
* Invert shown only when the lever has 2+ mappings (alone it equals Reversed). Reversed is applied
  before the idle / end zones, Invert after.
* Bottom buttons pushed down to the panel's edge: Revert | Save profile | Check live >.

## X-Plane bindings (learned in the Concorde test)

* An axis X-Plane still binds to a throttle fights Smart Levers on the cockpit levers, even with
  override_throttles on. A mapped axis must not be bound in X-Plane.
* Any assignment number other than 0 means "bound". Done in 0.1.3: Levers page (list, status line,
  help) and the README. Still to do: Mappings header and Check live.

## 0.1.13 decisions (Mappings simplified)

- Mappings header is read-only: name, axis, Reversed (+ help), bound warning, live bar. Name/axis/zones live on Levers.
- Dead zones moved to Levers: a cog at the end of the picked lever's line opens "Advanced lever settings"
  (Idle zone, End zone 0..20 %, hardware and lever bars, Reset, Close). JSON: `idle_zone`, `end_zone`;
  an old `dead_zone` fills both.
- Invert removed (screen and JSON; an old `invert` key is ignored). Reversed on the lever covers it.
- Engine split line on top of the body, only with 2+ attached levers; button labels preview the groups.
- Drives: an always-open list, one type per lever: Throttle (working), Prop and Mixture (greyed, later build).
  Reverse is not a lever: it moves to the future Actions/commands work.

## Later: buttons and actions (agreed direction, not designed in detail)

- The plugin creates a fixed pool of its own commands; users bind joystick buttons to them in X-Plane.
  The pool size is open; the button shifter plugin may be merged.
- Concorde: one "toggle reverse all" command, no per-engine reverse: wait with the command mapping screen.

## 0.1.16: prop and mixture

- One type per lever: Throttle, Prop or Mixture (a click on the name in Drives picks it; the engines stay).
- Prop and Mixture write the cockpit handles `sim/cockpit2/engine/actuators/prop_ratio` / `mixture_ratio`,
  only for the engines a lever drives, with no override (there is none for the prop lever; override_mixture
  bypasses the handle logic). Their axes must be unbound in X-Plane. Held detection as for throttles.
- Engine split and the two-levers warning work per type. Check live adds a bar row per type being written.

## 0.1.17: Profiles update mode

- Profiles: [+ New] [Duplicate] under the list; Rename (pen) and Delete (trash, click twice in 3 s) next to the
  picked profile's name. Delete is off for the profile being updated.
- Only Profiles is open until Update. [Update] makes the picked profile the one in use on this aircraft (the
  former "Activate profile on this aircraft") and opens Levers, Mappings and Check live; dimmed steps say why.
- [Exit update] (orange) leaves update mode; with unsaved changes it asks Save / Discard / Cancel. The profile
  keeps running. Picking another profile while updating only shows it ("Exit update on X first").
- New opens in update mode; Duplicate does not. At start no profile is in update mode.
- The status line says "Updating: X - unsaved changes" on every step; the steps' top line starts with the
  profile name in bold.
- Size button shows what a click gives (A+ / A-); each size step adds 2 px to every text.

## 0.1.25: Events

- An event: one lever, a zone (centre +- width, %; width 0 = a point; 0.1.26: it fires when a frame's move reaches it), a direction (Back = entered from above, Forward = from below,
  Either), a mode (Once; Repeat every N s while inside; Hold = command begin on entry, end on leaving), one command.
  A zone at an end of the travel can only be entered from one side (the editor warns).
- Hysteresis 1 %: past the zone's edge to count as left. A lever that starts inside a zone does not fire.
- Held commands end on leaving, Pause, the event switched off, its lever detached, the profile changed or stopped.
- The runner (shared/engine/EventRunner) is ticked and stopped by the ThrottleWriter with the levers; the logic
  (shared/events/EventLogic) is plain C++ and tested.
- Commands: X-Plane's Resources/plugins/Commands.txt as a tree split at '/', with a word filter (any order, any
  case; matches in bold), "In this profile" first, and "use <typed name>" for an aircraft's own command X-Plane
  knows. Test runs the command once.
- The bar: zones in colour, numbered badges above (moved aside when they would cover each other), the centres'
  percent below (close ones share a label), the live position line. The list rows start with the same number.
- One command per event; several (Actions) later. Events of a deleted lever stay in the file but are not shown.
- 0.1.26: the events are listed under their lever in the left tree (open); the right side shows the lever's bar
  and the picked event only. New event: at the lever's position now, +- 0. "Set to lever". The bar's ends read
  "back 0 %" and "100 % forward" (after Reversed).
- 0.1.27: up to 6 events per lever, each with a slot 1..6 kept for good (its badge number and colour; a new event
  takes the lowest free slot; events from before get slots in file order). The tree shows "Event N" and the state;
  the zone, direction, mode and command are in its tooltip. The zone is centre - L .. centre + R in whole percent
  ([-] [nn] [+] for each; JSON `left` / `right`, an old `width` fills both). Set to lever is a crosshair icon.
  "sim/none/none" is the placeholder of a new event: valid, never run, shown as "-", not "done".

## 0.1.31: shift layers

- A profile has 1..4 layers (`layers`, default 1 = no shift). Each mapping has a `layer` (default 1); a lever
  has one drive type per layer. Old profiles load as one layer.
- Commands: smart_levers/shift/next, previous (round), layer_1..4, hold_1..4 (that layer while held, then
  back). Dataref smart_levers/shift/layer (int, read-only). Always starts in layer 1 (plugin start, aircraft
  load, another profile); a layer past the profile's goes back to 1. Core logic: shared/levers/Shift.
- Leaving a layer: throttles it drove are held at their last value (the override stays on); prop / mixture
  handles are simply not written, so they stay.
- Pickup (`pickup`, default on): after a shift a cockpit lever is written again only once the hardware lever
  comes within 2 % of it or crosses it; the status line says "Lever A: move to N % to pick up Mixture 1".
  Off: cockpit levers jump to the hardware at once.
- UI: a "L2/3" badge on the status line (click = next); Mappings: Layers [-][n][+], Pickup, "Edit layer"
  buttons (the flying layer marked with a plane); Check live: the layer, waiting (pickup) and held (lock)
  marks. Events fire in every layer.

## 0.1.34: pickup helper, prop types, events in layer 1

- Pickup helper (src/overlay/PickupOverlay): a borderless, half-transparent window of its own. Shows while
  levers wait for pickup: a row per waiting engine, the cockpit lever's spot (triangle), the
  hardware lever (line) and the way to move; hides once all are picked up. 0.1.36: 4 s max (was 20). A shift with nothing to pick up flashes "Layer N" for 2 s.
  Per profile: `pickup_helper`, `layer_flash` (both on). 2D: top centre until dragged ([overlay] left/top in
  the ini); VR: in front of the user.
- Prop types, worked out from the aircraft: a governor range (acf_RSC_mingov_prp .. acf_RSC_redline_prp) =
  constant speed, the requested RPM is written; else a blade pitch range (acf_min_pitch .. acf_max_pitch) =
  manual pitch, prop_angle_degrees is written; else fixed pitch = no prop lever (Prop greyed in Mappings).
  acf_prop_type is logged with it, to learn its values. Mappings and Check live show the type and range.
- Events fire in shift layer 1 only (a lever has other jobs in the other layers); elsewhere they stop and
  held commands end. Per-layer events: later.

## Button Shifter (agreed design; core in 0.2.3, screens in 0.2.4) - replaces the old "Button Shifter" plugin

Source of the old plugin: button_shifter (git, last commit "Fixed static global variables, added inline") is
the latest; xp_button_shifter is the same code squashed as "Base Build v0.3".

### What it keeps from the old plugin
- Sets of button actions; a shift command picks the set; a button bound to slot N runs slot N of the set.
- Command actions: tap (once), repeat while held with acceleration (250 ms, 50 ms after 1 s, 10 ms after 3 s).
- Dataref actions: cycle through a list of values on each press.

### What changes
- Edited in the plugin window, not in hand-written .shift files. Import of old .shift files: later.
- No old command names are registered (a new implementation).
- Fixes: a dataref cycle starts at its FIRST value; double-only datarefs are written; array datarefs take an
  index (or all); new dataref actions: set a value, step +/- with min / max / wrap.
- New command action: real hold (command begin while pressed, end on release).
- "Find my button": pressing a bound hardware button highlights its slot.

### Independent of the lever layers
- Lever layers stay in the lever profile (up to 4). Button sets are a separate shift in the button profile.
- Up to 20 sets per button profile, 16 slots per set. A slot with no action does nothing (no sim/none/none).
- Commands: smart_levers/button/01..16 (bind hardware buttons once); smart_levers/set/next, previous,
  set_1..20, hold_1..20. Dataref smart_levers/set/current. Always starts in set 1.
- Status line: its own badge "S2/3 ALT" (set number, count, name) next to the layer badge.

### Profiles
- Folders: profiles/levers/*.json and profiles/buttons/*.json (existing lever profiles move once, on start).
- A button profile is not tied to an aircraft. One is active at a time (Activate / Update / Release like levers).
- Automatic switching, in smart_levers.ini (one profile can serve many aircraft):
  [buttons] default=<file>, and one line per aircraft: <acf file>=<profile file>. Set by "Use for this
  aircraft" on the button Profile page.

### Window
- Opens on Home: two large tiles, Smart Levers and Button Shifter, each with its live state (profile, layer or
  set). About, Donate, Pause and the size button are on Home. A small Home icon starts each part's step strip.
- Button Shifter steps: 1 Profile > 2 Sets > 3 Test. Sets: the sets on the left (name, the one in use marked),
  the picked set's slots on the right (slot, action, press type, known); a slot row opens its editor below
  (Command: tap / repeat / hold; Dataref: set / cycle / step, index; Nothing; Test). The command tree and the
  dataref finder are shared with Events.

### Code layout (for long-term review)
- src/app/      the plugin entry, the window shell, Home, About, the pickup overlay
- src/core/     shared by both: log, settings, ui (fonts, widgets, steps, theme), util, command list, finders
- src/levers/   Smart Levers: model (profile, store, set), engine (axes, writers, events, shift), pages
- src/shifter/  Button Shifter: model (button profile, store), engine (slots, sets, action runner), pages
- The move of today's files into src/app, src/core and src/levers is its own build: file moves and include
  paths only, no logic, so it reviews as a pure move.

## 0.2.1: the code layout (a move, no logic)

- src/app, src/core, src/levers/{model,engine,pages} (see src/README.md). Includes are written from src/.
- Lever profiles live in profiles/levers/; any left in profiles/ are moved there on start (logged), one already
  there is not overwritten. profiles/buttons/ is for the Button Shifter.
- Version 0.2 (build 1).

## 0.2.2: Home

- The window opens on Home (app/home): two large tiles, Smart Levers (its live state: the profile in use,
  running / paused / waits for Update, the layer) and Button Shifter (a placeholder page for now,
  shifter/pages/ShifterPage). Donate and About moved from the Profiles page to Home, under the tiles.
- A Home icon starts the Smart Levers step strip, and the Button Shifter's header.
- Page enum: Profiles..Events keep 0..4 (the step strip counts on it), then Home, Shifter.

## 0.2.3: Button Shifter core (no screens yet)

- core/shift/Shift (moved from levers/engine): one class for the lever layers and the button sets.
- shifter/model: ButtonProfile (20 sets x 16 slots), ButtonStore (profiles/buttons/*.json, format 1, only slots
  with an action are written), ButtonProfileSet (Activate / Release / New / Duplicate / Rename / Delete; default;
  per aircraft by .acf path, lowercase, in [buttons] of smart_levers.ini; an aircraft with neither keeps the one in use).
- shifter/engine/ActionLogic: a Cycle starts at the FIRST value (the old plugin skipped it); Step clamps or wraps;
  Repeat: 250 ms, 50 ms after 1 s, 10 ms after 3 s.
- shifter/engine/ButtonRunner: commands smart_levers/button/01..16 and smart_levers/set/next, previous,
  set_1..20, hold_1..20; dataref smart_levers/set/current (int, 1-based). Datarefs: double, float, int and their
  arrays (an index, or -1 = every element); not writable = logged once, skipped. A profile change or disable ends
  held commands. Pause is for the levers only: buttons keep working.
- Home tile shows the button profile and set; the status-line badge "S2/3 name" shows on the Button Shifter page.

## 0.2.4: Button Shifter screens

- Its own step strip after the Home icon: 1 Button profile > 2 Sets > 3 Test (Sets and Test need a profile in use).
  Page enum: ..., Home, ButtonProfiles, ButtonSets, ButtonTest (ShifterPage is gone).
- Button profile: list (in use: tick; "default", "this aircraft" tags), New (made and put in use) / Duplicate /
  Rename / Delete; Activate / Release (changes saved first); switches "For this aircraft" and "Default for other
  aircraft"; the sets; Save / Revert while the profile in use has changes.
- Sets: sets on the left (in use: tick; double-click puts it in use), New / Copy, name, move up / down, Delete
  (click twice; one set at least). The 16 slots on the right (chip by kind, summary, known / not); a click opens
  the editor in the same panel: Nothing / Command (Tap, Repeat, Hold) / Dataref (Element for arrays, -1 = all;
  Set with "Now", Cycle with "+ Now", Step with min / max / wrap), Test (once, as a tap, on the picked set), Clear,
  Browse (X-Plane's tree, "In this profile", a typed full name). Choices show a tick, not colour alone.
- Test: < Set N of M name >, the 16 slots as a 4 x 4 grid; the last pressed slot has a thick outline and a dot
  for 2 s, a held Repeat / Hold fills its tile; a click opens the slot in Sets.
- Shared with Events: core/commands/NameTree (the tree drawn) and XPlaneLists (Commands.txt and DataRefs.txt read
  once). CommandList reads DataRefs.txt too (type, writable, units); read-only datarefs are dimmed in the tree.
- ButtonRunner: Test_cai(set, slot), IsHeld_cai, DatarefInfo_cai (type, writable, array size, value now),
  ResetCycles_cai (sets moved / deleted / reverted).

## 0.2.5: the lookup list (commands and datarefs), the cockpit scan

- From Shared Cockpit, in src/core/aircraft: ManipTypes, ObjScan, Scanner, StopThread (namespace sl::aircraft;
  the Category enum moved into ManipTypes; ObjScan also keeps each control's first-line parameters, for 0.2.6).
  data/sl_manip_types.ini is Shared Cockpit's file with a Smart Levers header (same format, version 1);
  custom_sl_manip_types.ini replaces it. CMake: installed in the plugin folder, copied after each build, deployed.
- Cockpit: on aircraft load the .acf's objects are read in a thread; the result is cached in
  <plugin>/cache/<acf>_<hash of its path>.json and used again while the .acf and every object file keep their size
  and time. Stopped in XPluginStop.
- Lookup (sl_core): X-Plane's list + the cockpit's names. A cockpit name with an element ("x[1]") is its own entry
  (with X-Plane's type and description of x); its label is the cockpit tooltip; a knob's two commands get "+" / "-".
  Search: every word in label / name / description; score label (6 at start, 5) > last part (4, 3) > name (2) >
  description (1), +1 cockpit, -2 read-only; ties: shorter name. 200 rows at most, with the total.
- NameLookup (UI): empty field - Favourites, Recent, In this profile, This cockpit, X-Plane's tree; words - the
  ranked list. A star per row (lit square = favourite). Kept in smart_levers.ini [lookup] (10 recent, 60 favourites
  per kind, "name" or "name[1]"). Events and Sets use it in place of the bare tree.
- Cycle goes on from the dataref's value now when it is in the list (a two-value list is a true toggle), else
  the first value.

## 0.2.6: cockpit fill-in, dataref Hold, the live dataref list

- shifter/engine/ControlFill (sl_core): a name picked from the cockpit also takes the control's line: command ->
  tap; command_knob -> repeat; two-way command controls offer the other command ("Put on slot NN", the next free
  slot of the set, same press); toggle -> cycle on, off; radio -> set; push -> Hold down / up; delta, wrap ->
  step, min, max (wrap); axis_knob / axis_switch_* -> step = click; drag_axis(_pix), drag_xy, drag_rotate ->
  step a tenth of the range (1 for a whole range up to 10). Other types: the name only.
- DrefMode::Hold ("hold" in the JSON): values[0] on press, values[1] on release (held with a copy of the action,
  so a set change while held still releases right). Test holds it for 0.3 s. StopAll releases it.
- XPLM400 is defined (X-Plane 12): XPlaneLiveDatarefs_cai reads XPLMCountDataRefs / XPLMGetDataRefsByIndex /
  XPLMGetDataRefInfo, only the new ones each time; the lookup looks every 2 s. A dataref not in DataRefs.txt is
  added with "made by <plugin>" and a "plugin" chip (arrays as "float[]": their size is not asked, so no plugin
  accessor is called while listing).

## 0.2.7: the finder card

- The name line (Events' command, a slot's command / dataref) shows the name as text with its mark, [Find] and
  the pen (type the full name by hand; the pen turns into a tick while typing). The field no longer doubles as
  the search (it set an invalid name when words were typed before Browse).
- Find opens ui::NameFinder (core/commands/NameFinder, replaces NameLookup) over the page's full width, in place
  of its panels (Sets keeps its Save bar). Title ("Find a dataref for slot 01 (Set 1)"), Close; its own search
  field, active at once, Enter picks the first result, an eraser; filters All / Cockpit / X-Plane / Plugins
  (datarefs) and Writable only (datarefs, on). A pick fills the slot (cockpit fill-in as before) and closes it.
- Results grouped by folder (LookupIndex::Group_cai: the name without its last part), the groups in the order of
  their best hit, open on each new search; 20 rows per group, then "Show all N". Rows are two lines: the name's
  last part from the left (typed words in bold, ui_highlight_text_cai, shared with the tree), type and a
  cockpit / plugin tag on the right; the cockpit label and the description under it.
- No words: Favourites, Recent, In this profile (full names), This cockpit (by folder, closed), X-Plane's tree.
  A source filter with no words lists that source (up to 200).
- Status line on the Button Shifter pages: the button profile in use, the set, unsaved changes (it showed the
  lever profile's state). Fixed: "Other direction" vanished the frame after a cockpit pick (now kept per slot).

