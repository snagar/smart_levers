# Smart Levers - User Guide

Smart Levers maps your **physical levers** (joystick axes) to **X-Plane's engine levers**: throttle, prop and
mixture. One hardware lever can drive several engines, so two levers fly a four-engine aircraft. Levers can
also fire **X-Plane commands** at a point of their travel (events), for example thrust reversers.

Version 0.1 (beta). X-Plane 12, Windows, macOS and Linux. 2D and VR.

> **Smart Levers is free.** If it makes your flying better, a donation for the work is much appreciated:
> [PayPal](https://www.paypal.com/donate/?hosted_button_id=7PLEBGEGTQUXY) or
> [Ko-fi](https://ko-fi.com/snagardev). There is also a **Donate** button in the plugin (Profile page and About).

### Quick start: one hardware lever for all the throttles

1. Un-bind the lever's axis in X-Plane's joystick settings (section 1).
2. **Profile:** + New, give it a name. It opens in update mode.
3. **Levers:** move the lever, type a name, press + Add.
4. **Mappings:** Throttle on, click every engine badge, Save profile.

That's all: the throttles follow your lever. Check live and Events are optional.

---

## 1. Before you start: un-bind the axes in X-Plane

This is the most important step.

Open **X-Plane > Settings > Joystick** and set every axis you will use with Smart Levers to **none**.
If X-Plane still binds an axis to a throttle (or prop, mixture), X-Plane and Smart Levers both move the
cockpit lever and fight over it: the lever jumps or does not follow.

Smart Levers shows a **⚠** next to any axis X-Plane still binds.

Tip: make an X-Plane joystick profile without those axes and use it with the aircraft you fly with Smart Levers.

---

## 2. Install

1. Unzip `smart_levers` into `X-Plane 12/Resources/plugins/`.
2. Start X-Plane and load an aircraft.
3. Open the window: **Plugins > Smart Levers > Toggle Window**, or bind a key / button to the command
   `smart_levers/toggle_main_window`.

The plugin writes its files into its own folder:
- `smart_levers.ini` - its settings (window size, the profile in use, Pause);
- `profiles/` - your profiles, one `.json` file each;
- `smart_levers.log` - its log (X-Plane's Log.txt gets only the start line, warnings and errors).

---

## 3. The window

The top row shows the five steps. Work through them from left to right:

**Profile > Levers > Mappings > Check live > Events**

> **Only the first three steps are needed.** Profile, Levers and Mappings are all it takes to drive the
> engines from your levers, for example four throttles from one hardware lever. **Check live** and
> **Events** are **optional**: Check live only shows what is happening, and Events adds commands at points
> of a lever's travel. Skip them if you don't need them.

- A **✓** marks a step that is done; an **orange outline** marks the next one to do.
- Only **Profile** is open until you press **Update** on a profile (see below). Then the other steps open.

The bottom line has **Pause / Resume**, a short status message, and the size button:
- **A+** makes the window and text larger; **A−** goes back to the default size.
- In VR the window stays the same size as in 2D.

Every **(?)** opens a short help text. Click it again to close it.

---

## 4. Step 1 - Profile

A **profile** is a named lever setup, for example "Concorde 2 levers". Any aircraft can use any profile:
the aircraft a profile was used in are only noted, as information.

![The Profile page](images/profile.png)

- **+ New** makes an empty profile. It opens in update mode straight away.
- **Duplicate** copies the picked profile with all its levers, mappings and events.
- **✎ (pen)** renames the picked profile. **🗑** deletes it (click twice).

### Activate and Release

- **▶ Activate** (or a **double-click** on the profile in the list) makes the picked profile the one **in use**
  on this aircraft, without editing it. The **✓** moves to it, and the status line reads **Running: "name"**.
- **⏹ Release** (shown for the profile in use) stops using it: every lever goes back to X-Plane, and no
  profile is in use until you activate one again - also after a restart.

**Pause** is different: it is a short "hands off", and the profile stays in use.

### Update mode

Pick a profile and press **Update**. This:
- makes it the profile **in use** on this aircraft (the **✓** in the list), and
- opens the other steps for it.

The status line then reads **Updating: "name"**, and **unsaved changes** while there are any.

When you are done, press **Exit update**. If there are unsaved changes, it asks **Save / Discard / Cancel**.
The profile **keeps running** after you exit update: you stop editing, not flying.

To update another profile, exit update first.

When you load an aircraft the profile was **not** used in before, Smart Levers waits until you press Update
on it, so a profile never takes the levers of an aircraft you did not choose.

---

## 5. Step 2 - Levers

Add every physical lever you will use.

1. Press **+ New lever** (it is already listening).
2. **Move the lever** fully. The table shows the axis that moved; the status line reads **Found axis: N**.
3. Type a **Name** (up to 20 characters) and tick **Reversed** if the hardware reads backwards.
4. Press **+ Add**.

Repeat for each lever, then press **Done: continue to mapping**.

![The Levers page](images/levers.png)

### Changing a lever

Click a lever in the list on the left: the page is now in **update** state for that lever. Everything on
the right is for it: its name, Reversed, and **Give** (gives it the axis you move next). Click the same lever
again, or **Exit update**, to go back to adding new levers.

- **⛓ (detach)** takes the axis away from a lever. The lever keeps its mappings and events; move another
  lever and press **Give** to give it an axis again.
- **🗑** deletes a lever (click twice).
- **⚙** opens the lever's advanced settings: the **Idle zone** and **End zone** (dead zones at each end of
  the travel, 0-20 %). Both start at 0 %.
- If an axis is still bound in X-Plane, **Name:** turns orange, and **Add / Give** ask **Sure?** first.
- **Axes to log** writes every axis and its X-Plane binding to the log, for troubleshooting.

---

## 6. Step 3 - Mappings

Decide what each lever drives.

![The Mappings page](images/mappings.png)

1. Pick a lever on the left.
2. Under **Drives**, choose its type: **Throttle**, **Prop** or **Mixture** (one type per lever). Switch it on.
3. Click the **engine badges** it drives (filled = driven).

With two or more levers of the same type, the **Engine split** buttons share the engines out for you:
- **Split** - in groups (2 levers, 4 engines: 1-2 | 3-4);
- **One each** - lever 1 > engine 1, lever 2 > engine 2 ...;
- **All on <lever>** - the picked lever drives every engine.

Press **Save profile** when done.

How each type is written:
- **Throttle** uses X-Plane's throttle override. Engines no lever drives keep following X-Plane.
- **Prop** and **Mixture** move the cockpit handles, like a hardware lever. X-Plane has no override for
  them, so their axes **must** be un-bound in X-Plane.

If two levers drive the same engine, an orange line says so (the last lever wins).

---

## 7. Step 4 - Check live (optional)

This step changes nothing: your levers already work once you save the mappings (step 3). Use it to check
that the cockpit follows, or to find out why a lever doesn't.

Move each lever: its engines should follow on screen and in the cockpit.

- **Left:** each lever's position (the bar) and its raw hardware value (the thin orange tick).
- **Right:** one group per type, in the order of your levers, with a bar per engine:
  - **✓** - X-Plane keeps what Smart Levers writes;
  - **⚠ N** (orange) - something else moved it back N times in the last second: an axis still bound in
    X-Plane, or the aircraft's own plugin;
  - **⚠ 2** - two levers drive this engine;
  - **-** - no lever drives it; X-Plane keeps it.

Hover a bar to see which lever drives it. If nothing is written, the left side says why
(paused, waiting for Update, no mapping on).

---

## 8. Step 5 - Events (optional)

You don't need events to fly with Smart Levers. They are an extra, for commands that belong to a point of
a lever's travel, such as thrust reversers at idle.

An event runs an **X-Plane command** when a lever reaches a point of its travel. Up to **6 events per lever**.

### Make an event

1. Pick a lever on the left and move it to where the event should fire.
2. Press **+ New event**. It is made at the lever's position, as a point, and the command list opens.
3. Pick a command (see below).

The bar shows the lever's travel: **back 0 %** on the left, **100 % forward** on the right (after Reversed).
Each event has a numbered, coloured badge above its position. The number and colour stay with the event.

### The event's settings

![The Events page](images/events.png)

- **Position and optional zone**
  - **Centre %** - where the event is, with **−** / **+** (hold to repeat), or **⌖ Set to lever**.
  - **L** and **R** - widen the point into a zone: from the centre − L to the centre + R.
    Both 0 means a point.
- **Direction**
  - **Back** - fires when the lever reaches it moving back (from above);
  - **Forward** - moving forward (from below);
  - **Either** - both.
  - A zone at an end of the travel can only be reached from one side; an orange line warns you.
- **Mode**
  - **Once** - the command runs once;
  - **Repeat** - once, then every N seconds while the lever stays in the zone;
  - **Hold** - the command is held while the lever is in the zone, and let go when it leaves.
- **On / off** switch and **🗑 delete** (click twice) at the top.

An event fires even when the lever moves fast across it. A lever must move 1 % past a zone before it
counts as having left it, so a lever resting on the edge does not fire again and again.
Held commands are always let go: on leaving, on Pause, or when the event is switched off.

### Commands

- **Browse** opens X-Plane's command list as a tree (from `Resources/plugins/Commands.txt`).
  Type words in any order to filter it, for example `reverse toggle`.
- **In this profile** lists the commands your events already use.
- An **aircraft's own command** is not in that list: type its full name. When X-Plane knows it, a
  **use ... (typed)** line appears; click it.
- **▶ Test** runs the command once now.
- A new event starts with `sim/none/none`, a placeholder that never runs (shown as **-**).

In the list: **✓** X-Plane knows the command, **✗** it does not (now), **⛓** the lever has no axis.

### Example: Concorde thrust reversers

- Event 1: Centre 0, **Back**, Once, `sim/engines/thrust_reverse_toggle` - deploys at idle.
- Event 2: Centre 5, **Forward**, Once, the same command - stows when you push forward again.

---

## 9. Pause

**Pause** (bottom left, or the command `smart_levers/pause_toggle`) gives every lever back to X-Plane at once
and lets go of every held command. **Resume** takes them again. Pause is remembered between flights.

---

## 10. Commands you can bind

| Command | What it does |
|---|---|
| `smart_levers/toggle_main_window` | Show / hide the window |
| `smart_levers/pause_toggle` | Pause or resume the levers |
| `smart_levers/vr/bring_window_to_me` | VR: bring the window in front of you |
| `smart_levers/toggle_text_size` | Switch between the default and larger size |

---

## 11. Troubleshooting

| What you see | What to do |
|---|---|
| A cockpit lever jumps or does not follow | Un-bind that axis in X-Plane (section 1). Check live shows **⚠ N**. |
| A lever moves the wrong way | Tick **Reversed** on the lever (step 2). |
| A lever never reaches 0 % or 100 % | Raise its **Idle zone** / **End zone** (step 2, ⚙). |
| The other steps are greyed | Press **Update** on a profile (step 1). |
| Status: "waits for Update on this aircraft" | The profile was not used on this aircraft before: press Update. |
| An event shows ✗ | X-Plane does not know the command; check the name (an aircraft's command needs the aircraft loaded). |
| Something else | Press **Axes to log**, then send `smart_levers.log` from the plugin folder. |

---

## 12. About

**About** (Profile page) shows the version, the plugin's log level (Normal / Detailed), the text size, the
profiles folder (with **Copy the path**), the credits and the libraries used.

![The About window](images/about.png)

## 13. Free - and thank you

Smart Levers is **free**. It took a lot of design, coding and testing, so if you enjoy it, a donation is
much appreciated and helps keep it going:
[PayPal](https://www.paypal.com/donate/?hosted_button_id=7PLEBGEGTQUXY) or
[Ko-fi](https://ko-fi.com/snagardev) - or the **Donate** button in the plugin.

Designed by Snagar.Dev - coded by Claude.Ai.
