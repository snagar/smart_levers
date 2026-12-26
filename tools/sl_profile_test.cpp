// smart_levers - command-line test of the core (no X-Plane): profiles and lever arithmetic
//
//   sl_profile_test            runs every check, prints the failures, exits 1 when one fails
//   sl_profile_test --quiet    prints only the result line
//
// Writes into ./sl_profile_test_out/ (removed again at the end).

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "fmt/format.h"

#include "core/aircraft/Cockpit.h"
#include "core/aircraft/CockpitCache.h"
#include "core/aircraft/ManipTypes.h"
#include "core/aircraft/ObjScan.h"
#include "core/commands/CommandList.h"
#include "core/commands/Lookup.h"
#include "levers/engine/EventLogic.h"
#include "levers/engine/LeverMath.h"
#include "core/shift/Shift.h"
#include "shifter/engine/ActionLogic.h"
#include "shifter/engine/ControlFill.h"
#include "shifter/model/ButtonStore.h"
#include "core/log/Log.h"
#include "levers/model/ProfileStore.h"
#include "core/settings/Settings.h"
#include "core/util/Utils.h"

namespace {

int  gFailed = 0;
int  gPassed = 0;
bool gQuiet  = false;

// Counts one check; prints it when it fails.
void Check_cai(bool ok, const std::string& what)
{
    if (ok) {
        ++gPassed;
        return;
    }
    ++gFailed;
    std::printf("FAIL: %s\n", what.c_str());
}

// True when two floats are close.
bool Near_cai(float a, float b)
{
    return std::fabs(a - b) < 1e-4f;
}

// The Concorde example: two levers, four engines in two groups.
sl::profile::Profile Concorde_cai()
{
    using namespace sl::profile;
    Profile p;
    p.name = "Concorde 2 levers";
    Lever& a = p.AddLever_cai("Lever A", 24);
    a.mappings.push_back(Mapping{true, Kind::Throttle, {1, 2}, {}});
    a.mappings.push_back(Mapping{false, Kind::Reverse, {1, 2, 3, 4}, {}});
    Lever& b = p.AddLever_cai("Lever B", 25);
    Mapping custom{true, Kind::Throttle, {3, 4}, {}};
    custom.target = Target{true, "Concorde/engines/throttle_lever", {2, 3}, 0.0f, 1.0f, true};
    b.mappings.push_back(custom);
    p.events.push_back(Event{true, "L1", 0.02f, 0.01f, 0.01f, 1, Direction::Backward, "sim/engines/thrust_reverse_hold", FireMode::Hold, 0.5f});
    p.NoteUsedIn_cai("CONCORDE FXP", "Aircraft/Concorde FXP/CONCORDE_FXP.acf", "2026-11-29");
    return p;
}

// Lever arithmetic: reversed, idle and end zones, engine groups.
void TestMath_cai()
{
    using namespace sl::levers;
    Check_cai(Near_cai(Position_cai(0.5f, false, 0.0f, 0.0f), 0.5f), "position: middle");
    Check_cai(Near_cai(Position_cai(0.2f, true, 0.0f, 0.0f), 0.8f), "position: reversed");
    Check_cai(Near_cai(Position_cai(0.01f, false, 0.02f, 0.02f), 0.0f), "position: inside the idle dead zone");
    Check_cai(Near_cai(Position_cai(0.99f, false, 0.02f, 0.02f), 1.0f), "position: inside the full dead zone");
    Check_cai(Near_cai(Position_cai(0.5f, false, 0.02f, 0.02f), 0.5f), "position: the middle stays the middle");
    Check_cai(Near_cai(Position_cai(-0.3f, false, 0.0f, 0.0f), 0.0f) && Near_cai(Position_cai(1.4f, false, 0.0f, 0.0f), 1.0f), "position: clamped");
    Check_cai(Near_cai(Position_cai(0.55f, false, 0.1f, 0.0f), 0.5f), "position: idle zone only");
    Check_cai(Near_cai(Position_cai(0.45f, false, 0.0f, 0.1f), 0.5f), "position: end zone only");

    const sl::profile::Profile p = Concorde_cai();
    std::vector<float> axes(30, 0.0f);
    axes[24] = 0.75f;
    axes[25] = 0.25f;
    const EngineOutputs t = Compute_cai(p, sl::profile::Kind::Throttle, axes, 4);
    const float a = Position_cai(0.75f, false, 0.0f, 0.0f), b = Position_cai(0.25f, false, 0.0f, 0.0f);   // new levers: no dead zone
    Check_cai(t.any && t.mapped[0] && t.mapped[1] && t.mapped[2] && t.mapped[3], "throttle: all 4 engines mapped");
    Check_cai(Near_cai(t.value[0], a) && Near_cai(t.value[1], a), "throttle: lever A drives engines 1 and 2");
    Check_cai(Near_cai(t.value[2], b) && Near_cai(t.value[3], b), "throttle: lever B drives engines 3 and 4");
    Check_cai(!t.mapped[4], "throttle: engine 5 not mapped");
    const EngineOutputs r = Compute_cai(p, sl::profile::Kind::Reverse, axes, 4);
    Check_cai(!r.any, "reverse: the switched-off mapping drives nothing");
    sl::profile::Profile pm = Concorde_cai();
    pm.levers[1].mappings.front().kind = sl::profile::Kind::Prop;
    const EngineOutputs pt = Compute_cai(pm, sl::profile::Kind::Throttle, axes, 4);
    const EngineOutputs pp = Compute_cai(pm, sl::profile::Kind::Prop, axes, 4);
    Check_cai(pt.mapped[0] && !pt.mapped[2] && pp.mapped[2] && !pp.mapped[0] && Near_cai(pp.value[3], b),
              "prop: a prop lever drives only its engines' props");
    const EngineOutputs two = Compute_cai(p, sl::profile::Kind::Throttle, axes, 2);
    Check_cai(two.mapped[0] && !two.mapped[2], "throttle: engines past the aircraft's count are left out");
    std::vector<float> few(10, 0.0f);
    Check_cai(!Compute_cai(p, sl::profile::Kind::Throttle, few, 4).any, "throttle: an axis that is not there drives nothing");

    AxisLearner learner;
    std::vector<float> v(30, 0.5f);
    learner.Start_cai(v);
    Check_cai(learner.Best_cai(0.15f) == -1, "learner: nothing moved yet");
    v[7] = 0.55f;
    v[24] = 0.9f;
    learner.Feed_cai(v);
    v[24] = 0.6f;
    learner.Feed_cai(v);
    Check_cai(learner.Best_cai(0.15f) == 24, "learner: the axis that moved most is picked");
    Check_cai(Near_cai(learner.Moved_cai(24), 0.4f), "learner: the largest move is kept");
}

// Profiles: ids, JSON round trip, files.
void TestProfiles_cai(const std::filesystem::path& folder)
{
    using namespace sl::profile;
    Profile p = Concorde_cai();
    Check_cai(p.levers[0].id == "L1" && p.levers[1].id == "L2" && p.nextLeverId == 3, "ids: L1, L2, next 3");
    p.RemoveLever_cai("L1");
    Check_cai(p.levers.size() == 1 && !p.events[0].enabled, "remove a lever: its event is switched off");
    Lever& c = p.AddLever_cai("Lever C", 26);
    Check_cai(c.id == "L3", "ids: never reused after a delete");

    // Detach keeps everything; the axis can be given back; a detached lever drives nothing.
    Profile d = Concorde_cai();
    d.DetachLever_cai("L1");
    Check_cai(d.levers[0].axis == -1 && d.levers[0].mappings.size() == 2 && d.events[0].enabled, "detach: mappings and events kept");
    Check_cai(d.AttachedLevers_cai() == 1 && d.LeverOnAxis_cai(24) == nullptr, "detach: axis 24 is free");
    std::vector<float> axes(30, 0.75f);
    const sl::levers::EngineOutputs out = sl::levers::Compute_cai(d, Kind::Throttle, axes, 4);
    Check_cai(!out.mapped[0] && out.mapped[2], "detach: a detached lever drives nothing");
    d.FindLever_cai("L1")->axis = 27;
    Check_cai(d.LeverOnAxis_cai(27) && d.LeverOnAxis_cai(27)->id == "L1", "detach: another axis given back");
    Check_cai(d.LeverNameTaken_cai("lever a") && !d.LeverNameTaken_cai("Lever A", "L1") && !d.LeverNameTaken_cai("Lever Z"),
              "names: taken, any case, except itself");

    const Profile original = Concorde_cai();
    const std::string text = ProfileStore::ToJson_cai(original);
    Check_cai(text.find("\"_warning\"") < text.find("\"format\""), "json: the warning comes first");
    Profile back;
    std::string error;
    Check_cai(ProfileStore::FromJson_cai(text, back, error), "json: reads back (" + error + ")");
    Check_cai(back.name == original.name && back.levers.size() == 2 && back.events.size() == 1, "json: name, levers, events");
    Check_cai(back.levers[1].mappings[0].target.custom && back.levers[1].mappings[0].target.index == std::vector<int>{2, 3},
              "json: custom target kept");
    Check_cai(back.levers[0].mappings[0].engines == std::vector<int>{1, 2}, "json: engines kept");
    Check_cai(back.events[0].lever == "L1" && back.events[0].mode == FireMode::Hold && back.events[0].enabled, "json: event kept");
    Check_cai(ProfileStore::ToJson_cai(back) == text, "json: written again, the same text");

    Profile bad;
    Check_cai(!ProfileStore::FromJson_cai("{ not json", bad, error), "json: broken text refused");
    Check_cai(!ProfileStore::FromJson_cai("{\"format\": 99, \"name\": \"x\"}", bad, error), "json: newer format refused");
    const std::string handEdited = "// my notes\n{ \"format\": 1, \"name\": \"Hand\", /* old */ \"levers\": "
                                   "[ { \"name\": \"X\", \"axis\": 3, \"mappings\": [ { \"kind\": \"throttle\", \"engines\": [3, 1, 1, 40] } ] } ] }";
    Check_cai(ProfileStore::FromJson_cai(handEdited, bad, error), "json: comments accepted (" + error + ")");
    Check_cai(bad.levers.size() == 1 && bad.levers[0].id == "L1" && bad.nextLeverId == 2, "json: a lever without an id gets one");
    const std::string older = "{ \"format\": 1, \"name\": \"Old\", \"levers\": [ { \"id\": \"L1\", \"name\": \"X\", \"axis\": 3, "
                              "\"dead_zone\": 0.05, \"mappings\": [ { \"kind\": \"throttle\", \"invert\": true } ] } ] }";
    Profile old;
    Check_cai(ProfileStore::FromJson_cai(older, old, error) && old.levers.size() == 1 && Near_cai(old.levers[0].idleZone, 0.05f)
                  && Near_cai(old.levers[0].endZone, 0.05f), "json: an old dead_zone becomes both zones");
    Check_cai(bad.levers[0].mappings[0].engines == std::vector<int>{1, 3}, "json: engines cleaned (sorted, once, in range)");

    std::vector<std::string> problems;
    Check_cai(ProfileStore::LoadAll_cai(folder, problems).empty() && std::filesystem::is_directory(folder),
              "files: the folder is created");
    Profile one = Concorde_cai();
    Check_cai(ProfileStore::Save_cai(one, folder, error) && one.file.filename() == "concorde_2_levers.json", "files: saved by name");
    Profile two = Concorde_cai();
    Check_cai(ProfileStore::Save_cai(two, folder, error) && two.file.filename() == "concorde_2_levers_2.json",
              "files: the same name gets _2");
    Check_cai(ProfileStore::Rename_cai(two, "Twin jet", folder, error) && two.file.filename() == "twin_jet.json" &&
                  !std::filesystem::exists(folder / "concorde_2_levers_2.json"),
              "files: rename moves the file");
    std::string writeError;
    sl::Utils::WriteFileSafely_cai(folder / "broken.json", "{ nope", writeError);
    problems.clear();
    const std::vector<Profile> all = ProfileStore::LoadAll_cai(folder, problems);
    Check_cai(all.size() == 2 && all[0].name == "Concorde 2 levers" && all[1].name == "Twin jet", "files: two read, sorted by name");
    Check_cai(problems.size() == 1 && std::filesystem::exists(folder / "broken.json"), "files: a broken file is reported, not deleted");
    Check_cai(ProfileStore::Remove_cai(two, error) && !std::filesystem::exists(two.file), "files: delete");
}

// Settings: ini round trip and the warning header.
void TestSettings_cai()
{
    sl::settings::Settings s;
    s.window.width[0] = 700;
    s.window.height[0] = 400;
    s.window.sizeStep = 1;
    s.window.width[1] = 780;
    s.window.height[1] = 460;
    s.activeProfile = "concorde_2_levers.json";
    s.paused = true;
    s.logLevel = 1;
    const std::string text = s.ToText_cai();
    Check_cai(text.rfind("; Smart Levers settings", 0) == 0 && text.find("WARNING") != std::string::npos, "ini: warning header");
    sl::settings::Settings back;
    back.FromText_cai(text);
    Check_cai(back.window.width[0] == 700 && back.window.height[0] == 400 && back.activeProfile == s.activeProfile && back.paused &&
                  back.logLevel == 1,
              "ini: read back");
    Check_cai(back.window.sizeStep == 1 && back.window.Width_cai() == 780 && back.window.Height_cai() == 538,   // 460 saved: opens at least default tall
              "ini: the larger size and its own window size");
    sl::settings::Settings tiny;
    tiny.FromText_cai("[window]\nwidth=10\nheight=99999\n");
    Check_cai(tiny.window.width[0] == sl::info::kWindowMinWidth && tiny.window.height[0] == sl::info::kWindowMaxHeight,
              "ini: window size kept inside the limits");
    sl::settings::Settings fresh;
    Check_cai(fresh.window.Width_cai() == sl::info::kWindowWidth && fresh.window.Height_cai() == sl::info::kWindowHeight,
              "ini: default size when nothing is saved");
    fresh.window.sizeStep = 1;
    Check_cai(fresh.window.Width_cai() == sl::info::WindowWidthFor_cai(1) && sl::info::WindowWidthFor_cai(1) == 724 &&
                  sl::info::WindowHeightFor_cai(1) == 538,
              "ini: larger = +12 % (724 x 538)");
    Check_cai(fresh.window.Remember_cai(800, 520) && !fresh.window.Remember_cai(800, 520) && fresh.window.width[0] == 0,
              "ini: each size remembers its own window size");
    sl::settings::Settings unknown;
    unknown.FromText_cai("[window]\nsize=largest\n");
    Check_cai(unknown.window.sizeStep == 0, "ini: a size not offered yet is ignored");
}

// Prints mirrored log lines (warnings) unless --quiet.
void Print_cai(const char* line)
{
    if (!gQuiet)
        std::printf("  log: %s\n", line);
}

} // namespace

// Lever events: entering the zone, the direction, the hysteresis, Repeat and Hold.
void TestEvents_cai()
{
    using namespace sl::events;
    using sl::profile::Direction;
    using sl::profile::Event;
    using sl::profile::FireMode;
    Event back;                                     // the Concorde's reverse: 0..3 %, moving back
    back.centre = 0.015f;
    back.left = back.right = 0.015f;
    back.direction = Direction::Backward;
    EventState s;
    Check_cai(!Step_cai(back, s, 0.0f, 0.0).once, "event: a lever that starts inside does not fire");
    Step_cai(back, s, 0.5f, 0.1);                   // leaves
    Check_cai(Step_cai(back, s, 0.01f, 0.2).once, "event: entered moving back fires");
    Check_cai(!Step_cai(back, s, 0.0f, 0.3).once, "event: once only while inside");
    Check_cai(!Step_cai(back, s, 0.035f, 0.4).once && s.inside, "event: on the edge it has not left (hysteresis)");
    Step_cai(back, s, 0.2f, 0.5);
    Check_cai(!s.inside, "event: left past the hysteresis");
    Event fwd = back;
    fwd.centre = 0.05f;
    fwd.left = fwd.right = 0.01f;
    fwd.direction = Direction::Forward;
    EventState f;
    Step_cai(fwd, f, 0.0f, 0.0);
    Check_cai(Step_cai(fwd, f, 0.05f, 0.1).once, "event: entered moving forward fires");
    Step_cai(fwd, f, 0.5f, 0.2);
    Check_cai(!Step_cai(fwd, f, 0.05f, 0.3).once, "event: forward does not fire when entered moving back");
    Check_cai(ZoneUnreachable_cai([] { Event e; e.centre = 0.0f; e.left = e.right = 0.02f; e.direction = Direction::Forward; return e; }()),
              "event: a forward zone at the bottom end cannot be reached");
    Event hold = back;
    hold.mode = FireMode::Hold;
    EventState h;
    Step_cai(hold, h, 0.5f, 0.0);
    Check_cai(Step_cai(hold, h, 0.0f, 0.1).begin, "event hold: begins on entry");
    Check_cai(Step_cai(hold, h, 0.5f, 0.2).end, "event hold: ends on leaving");
    Step_cai(hold, h, 0.0f, 0.3);
    Check_cai(Stop_cai(hold, h).end && !h.seen, "event hold: Stop ends what is held");
    Event rep = back;
    rep.mode = FireMode::Repeat;
    rep.repeatS = 0.5f;
    EventState r;
    Step_cai(rep, r, 0.5f, 0.0);
    Check_cai(Step_cai(rep, r, 0.0f, 1.0).once && !Step_cai(rep, r, 0.0f, 1.2).once && Step_cai(rep, r, 0.0f, 1.6).once,
              "event repeat: on entry, then every repeatS");

    Event point;                                    // a point (width 0) at 50 %
    point.centre = 0.5f;
    point.left = point.right = 0.0f;
    point.direction = Direction::Forward;
    EventState pt;
    Step_cai(point, pt, 0.2f, 0.0);
    Check_cai(Step_cai(point, pt, 0.8f, 0.1).once && !pt.inside, "event: a fast move across a point fires, and has left it");
    Check_cai(!Step_cai(point, pt, 0.3f, 0.2).once, "event: crossing a forward point moving back does not fire");
    Check_cai(Step_cai(point, pt, 0.6f, 0.3).once, "event: crossing it forward again fires");
    Event bottom = point;                           // a point at 0 %, moving back
    bottom.centre = 0.0f;
    bottom.direction = Direction::Backward;
    EventState bt;
    Step_cai(bottom, bt, 0.4f, 0.0);
    Check_cai(Step_cai(bottom, bt, 0.0f, 0.1).once, "event: a point at 0 % fires when the lever reaches 0 moving back");

    sl::profile::Profile slots;
    for (int i = 0; i < 3; ++i) {
        Event e;
        e.lever = "L1";
        slots.events.push_back(e);
    }
    slots.events[1].slot = 5;
    slots.FixEventSlots_cai();
    Check_cai(slots.events[0].slot == 1 && slots.events[1].slot == 5 && slots.events[2].slot == 2 && slots.FreeEventSlot_cai("L1") == 3,
              "event slots: kept, the missing ones get the lowest free");
    Event lr;
    lr.centre = 0.02f;
    lr.left = 0.02f;
    lr.right = 0.03f;
    Check_cai(Near_cai(ZoneLow_cai(lr), 0.0f) && Near_cai(ZoneHigh_cai(lr), 0.05f), "event zone: left and right of the centre");

    CommandList list;
    list.Parse_cai("sim/none/none                         Do nothing.\n"
                   "sim/engines/thrust_reverse_toggle     Toggle thrust reversers.\r\n"
                   "sim/engines/thrust_reverse_hold       Hold thrust reverse at max.\n"
                   "laminar/c172/door                     Open the door.\n"
                   "\n# not a command\n");
    Check_cai(list.All_cai().size() == 4 && list.All_cai()[1].description == "Toggle thrust reversers.", "commands: parsed");
    const CommandNode tree = list.Tree_cai("rev THRUST");
    Check_cai(tree.children.size() == 1 && tree.children[0].label == "sim" && tree.children[0].children.size() == 1
                  && tree.children[0].children[0].children.size() == 2,
              "commands: the filter keeps the matching branch (words in any order, any case)");
    Check_cai(list.Tree_cai("").children.size() == 2, "commands: no filter, every top folder");

    CommandList drefs;
    drefs.Parse_cai("2 1004 Sun Oct 12 2025\n"
                    "sim/cockpit/autopilot/heading_mag\tfloat\ty\tdegm\tAutopilot heading\n"
                    "sim/flightmodel/engine/ENGN_running\tint[16]\tn\tboolean\tEngine running\r\n"
                    "sim/cockpit2/switches/landing_lights_switch\tfloat[64]\ty\t???\n",
                    CommandList::Datarefs::Yes);
    Check_cai(drefs.All_cai().size() == 3 && drefs.All_cai()[0].type == "float" && drefs.All_cai()[0].writable
                  && drefs.All_cai()[0].description == "Autopilot heading (degm)" && !drefs.All_cai()[1].writable
                  && drefs.All_cai()[1].type == "int[16]" && drefs.All_cai()[2].description.empty(),
              "datarefs: DataRefs.txt parsed (type, writable, units)");
    Check_cai(drefs.Find_cai("sim/flightmodel/engine/ENGN_running") != nullptr && drefs.Find_cai("sim/x") == nullptr,
              "datarefs: found by name");
}

// Shift layers: which mappings count, and pickup after a shift.
void TestLayers_cai()
{
    using namespace sl::levers;
    using sl::profile::Kind;
    sl::profile::Profile p;
    p.name = "ATR";
    p.layers = 2;
    sl::profile::Lever l;
    l.id = "L1";
    l.axis = 0;
    l.mappings.push_back(sl::profile::Mapping{true, Kind::Throttle, {1}, {}, 1});
    l.mappings.push_back(sl::profile::Mapping{true, Kind::Mixture, {1}, {}, 2});
    p.levers.push_back(l);
    const std::vector<float> axes{0.7f};
    Check_cai(Compute_cai(p, Kind::Throttle, axes, 2, 1).mapped[0] && !Compute_cai(p, Kind::Mixture, axes, 2, 1).any,
              "layers: layer 1 drives the throttle only");
    Check_cai(!Compute_cai(p, Kind::Throttle, axes, 2, 2).any && Compute_cai(p, Kind::Mixture, axes, 2, 2).mapped[0],
              "layers: layer 2 drives the mixture only");
    Check_cai(Compute_cai(p, Kind::Throttle, axes, 2, 3).mapped[0], "layers: a layer past the profile's counts as layer 1");
    Pickup up{true, 0};
    Check_cai(!PickedUp_cai(up, 0.8f, 0.3f) && up.pending, "pickup: far from the target, not yet");
    Check_cai(!PickedUp_cai(up, 0.6f, 0.3f), "pickup: closer, same side, not yet");
    Check_cai(PickedUp_cai(up, 0.1f, 0.3f) && !up.pending, "pickup: crossing the target picks it up");
    Pickup near{true, 0};
    Check_cai(PickedUp_cai(near, 0.31f, 0.3f), "pickup: within 2 % picks it up");
    sl::Shift sh;
    sh.Next_cai(3);
    sh.Next_cai(3);
    const int third = sh.Layer_cai();
    sh.Next_cai(3);
    Check_cai(third == 3 && sh.Layer_cai() == 1, "shift: next cycles 1 > 2 > 3 > 1");
    sh.Previous_cai(3);
    Check_cai(sh.Layer_cai() == 3, "shift: previous goes round the other way");
    sh.Set_cai(2, 3);
    sh.HoldBegin_cai(3, 3);
    const int held = sh.Layer_cai();
    sh.HoldEnd_cai(3);
    Check_cai(held == 3 && sh.Layer_cai() == 2, "shift: hold is that layer while held, then back");
    sh.Set_cai(4, 3);
    Check_cai(sh.Layer_cai() == 2, "shift: a layer past the profile's is ignored");
    sh.Clamp_cai(1);
    Check_cai(sh.Layer_cai() == 1, "shift: fewer layers: back to 1");
    sl::profile::Profile back;
    std::string error;
    Check_cai(sl::profile::ProfileStore::FromJson_cai(sl::profile::ProfileStore::ToJson_cai(p), back, error) && back.layers == 2
                  && back.levers[0].mappings[1].layer == 2 && back.pickup && back.pickupHelper && back.layerFlash,
              "layers: saved and read back");
}

// Button Shifter: the actions' arithmetic and the button profile files.
void TestButtons_cai()
{
    using namespace sl::shifter;
    std::vector<double> parsed;
    Check_cai(ParseValues_cai(" 0, 1;2.5  -3 ", parsed) && parsed.size() == 4 && parsed[2] == 2.5 && parsed[3] == -3.0
                  && FormatValues_cai(parsed) == "0, 1, 2.5, -3",
              "buttons: values typed and shown");
    Check_cai(!ParseValues_cai("1, x", parsed) && parsed.size() == 4, "buttons: a bad value keeps the values");
    Action summary;
    summary.kind = ActionKind::Dataref;
    summary.dataref = "sim/a/b";
    summary.index = 2;
    summary.mode = DrefMode::Step;
    summary.step = -1.0;
    summary.min = 0.0;
    summary.max = 4.0;
    summary.wrap = true;
    Action cmd;
    cmd.kind = ActionKind::Command;
    cmd.command = "sim/c";
    cmd.press = Press::Repeat;
    Check_cai(ActionSummary_cai(summary) == "sim/a/b [2] -1 in 0..4 wrap" && ActionSummary_cai(cmd) == "sim/c (repeat)"
                  && ActionSummary_cai(Action{}).empty(),
              "buttons: a slot's summary line");
    int at = -1;
    const std::vector<double> values{0.0, 1.0};
    const double first = CycleNext_cai(values, at), second = CycleNext_cai(values, at), third = CycleNext_cai(values, at);
    Check_cai(first == 0.0 && second == 1.0 && third == 0.0, "buttons: a cycle starts with its first value, then round");
    Check_cai(StepValue_cai(9.5, 1.0, 0.0, 10.0, false) == 10.0 && StepValue_cai(10.0, 1.0, 0.0, 10.0, true) == 0.0
                  && StepValue_cai(0.0, -1.0, 0.0, 10.0, true) == 10.0 && StepValue_cai(0.0, -1.0, 0.0, 10.0, false) == 0.0,
              "buttons: step stops at the ends, or wraps round");
    Check_cai(RepeatInterval_cai(0.5) == 0.25 && RepeatInterval_cai(2.0) == 0.05 && RepeatInterval_cai(4.0) == 0.01,
              "buttons: repeat gets faster (250, 50, 10 ms)");
    ButtonProfile p;
    p.name = "MOZA MTQ buttons";
    p.sets.push_back(ButtonSet{"HDG", {}});
    p.sets.push_back(ButtonSet{"ALT", {}});
    Action c;
    c.kind = ActionKind::Command;
    c.command = "sim/autopilot/heading_up";
    c.press = Press::Repeat;
    p.sets[0].slots[0] = c;
    Action d;
    d.kind = ActionKind::Dataref;
    d.dataref = "sim/cockpit2/autopilot/alt_vvi_is_showing_vvi";
    d.mode = DrefMode::Cycle;
    d.values = {0, 1};
    p.sets[1].slots[2] = d;
    Action st;
    st.kind = ActionKind::Dataref;
    st.dataref = "sim/cockpit2/engine/actuators/mixture_ratio";
    st.index = 1;
    st.mode = DrefMode::Step;
    st.step = -0.1;
    st.wrap = true;
    p.sets[1].slots[15] = st;
    ButtonProfile back;
    std::string error;
    Check_cai(ButtonStore::FromJson_cai(ButtonStore::ToJson_cai(p), back, error) && back.sets.size() == 2 && back.sets[1].name == "ALT"
                  && back.sets[0].slots[0].press == Press::Repeat && back.sets[1].slots[2].values.size() == 2
                  && back.sets[1].slots[15].index == 1 && back.sets[1].slots[15].wrap && back.sets[1].slots[1].kind == ActionKind::None
                  && back.UsedSlots_cai() == 3,
              "buttons: a profile is saved and read back (only slots with an action)");
    ButtonProfile none;
    Check_cai(ButtonStore::FromJson_cai("{ \"name\": \"Empty\" }", none, error) && none.sets.size() == 1,
              "buttons: a profile with no sets gets one");
}

// The cockpit scan: switch types, OBJ lines, the cache, the lookup list.
void TestCockpit_cai(const std::filesystem::path& folder)
{
    using namespace sl::aircraft;
    namespace fs = std::filesystem;
    std::filesystem::path used;
    const ManipTypeSet types = LoadTypesFile_cai(SL_DATA_DIR, used);
    Check_cai(types.problems.empty() && types.types.size() == 21 && types.Find_cai("command_knob") && types.Find_cai("drag_rotate")
                  && types.ignored.contains("wheel"),
              "cockpit: the shipped sl_manip_types.ini reads without problems");
    // A small aircraft: an .acf listing one object, and the cockpit object found by name.
    std::error_code ec;
    fs::remove_all(folder, ec);
    fs::create_directories(folder / "objects", ec);
    std::string error;
    sl::Utils::WriteFileSafely_cai(folder / "Test.acf", "I\n1100 Version\nP _obja/0/_v10_att_file_stl panel.obj\n", error);
    sl::Utils::WriteFileSafely_cai(folder / "objects" / "panel.obj",
                                   "A\n800\nOBJ\n"
                                   "ATTR_manip_command_knob hand laminar/b58/hdg_up laminar/b58/hdg_down HDG knob\n"
                                   "ATTR_manip_toggle hand 1 0 sim/cockpit2/switches/fuel_pump_on[1] FUEL PUMP 2\n"
                                   "ATTR_manip_toggle hand 1 0 sim/cockpit2/switches/fuel_pump_on[1] FUEL PUMP 2\n"
                                   "ATTR_manip_delta hand 1 1 0 10 laminar/b58/brightness BRIGHT\n"
                                   "ATTR_manip_wheel 0.5\n", error);
    sl::Utils::WriteFileSafely_cai(folder / "Test_cockpit.obj", "A\n800\nOBJ\nATTR_manip_command hand sim/lights/beacon_lights_toggle BEACON\n", error);
    const AircraftScan scan = ScanAircraft_cai(folder / "Test.acf", types);
    Check_cai(scan.error.empty() && scan.files.size() == 2 && scan.controls.size() == 4 && scan.controls[0].tooltip == "BEACON"
                  && scan.controls[1].refs.size() == 2 && scan.controls[2].clickAreas == 2 && scan.controls[2].params.size() == 4
                  && scan.controls[2].params[1] == "1" && scan.notUsed.at("wheel") == 1,
              "cockpit: the .acf's objects and the cockpit object read, click areas merged, the values kept");
    AircraftScan back;
    Check_cai(CacheFromJson_cai(CacheToJson_cai(scan), back, error) && back.controls.size() == 4 && back.controls[1].tooltip == "HDG knob"
                  && back.controls[2].params == scan.controls[2].params && CacheIsFresh_cai(back),
              "cockpit cache: written and read back, fresh");
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));   // the stamps count seconds
    sl::Utils::WriteFileSafely_cai(folder / "objects" / "panel.obj", "A\n800\nOBJ\nchanged\n", error);
    Check_cai(!CacheIsFresh_cai(back), "cockpit cache: old once an object file changed");
    Check_cai(CachePathFor_cai("/c", "/x/Test.acf").filename().string().rfind("Test_", 0) == 0, "cockpit cache: named after the .acf");

    // The lookup list: X-Plane's list merged with the cockpit's.
    using namespace sl::events;
    CommandList drefs;
    drefs.Parse_cai("sim/cockpit2/switches/fuel_pump_on\tint[8]\ty\tboolean\tFuel pump on\n"
                    "sim/cockpit2/switches/landing_lights_on\tint\ty\tboolean\tLanding lights\n"
                    "sim/flightmodel/engine/ENGN_running\tint[8]\tn\tboolean\tEngine running\n",
                    CommandList::Datarefs::Yes);
    LookupIndex index;
    index.Build_cai(LookupKind::Dataref, drefs, scan.controls);
    const int pump = index.Find_cai("sim/cockpit2/switches/fuel_pump_on[1]");
    Check_cai(index.All_cai().size() == 5 && pump >= 0 && index.All_cai()[static_cast<std::size_t>(pump)].label == "FUEL PUMP 2"
                  && index.All_cai()[static_cast<std::size_t>(pump)].type == "int[8]" && index.Cockpit_cai().size() == 2,
              "lookup: the cockpit's datarefs added (an element of an array is its own entry, with X-Plane's type)");
    const LookupIndex::Result r = index.Search_cai("PUMP fuel", 10);
    Check_cai(r.total == 2 && r.hits.front() == pump, "lookup: words in any order, the cockpit label ranked first");
    Check_cai(index.Search_cai("running", 10).total == 1 && index.Search_cai("nothing here", 10).total == 0, "lookup: by description; no match");
    LookupIndex cmds;
    cmds.Build_cai(LookupKind::Command, CommandList{}, scan.controls);
    const int down = cmds.Find_cai("laminar/b58/hdg_down");
    Check_cai(cmds.All_cai().size() == 3 && down >= 0 && cmds.All_cai()[static_cast<std::size_t>(down)].label == "HDG knob -",
              "lookup: a knob's two commands labelled + and -");
    std::string name;
    int element = 0;
    SplitIndex_cai("a/b[12]", name, element);
    const bool split = name == "a/b" && element == 12;
    SplitIndex_cai("a/b[x]", name, element);
    Check_cai(split && name == "a/b[x]" && element == -1, "lookup: name[index] split");

    // The Cockpit: a scan in the background, then the cache.
    fs::remove_all(folder / "objects", ec);
    fs::create_directories(folder / "objects", ec);
    sl::Utils::WriteFileSafely_cai(folder / "objects" / "panel.obj", "A\n800\nOBJ\nATTR_manip_radio hand 2 sim/a/b MODE 2\n", error);
    Cockpit cockpit;
    cockpit.SetFolders_cai(SL_DATA_DIR, folder / "cache");
    cockpit.AircraftLoaded_cai(folder / "Test.acf", "Test");
    for (int i = 0; i < 200 && !cockpit.Poll_cai(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Check_cai(cockpit.Controls_cai().size() == 2 && fs::exists(CachePathFor_cai(folder / "cache", folder / "Test.acf")),
              "cockpit: read in the background, cache written");
    Cockpit again;
    again.SetFolders_cai(SL_DATA_DIR, folder / "cache");
    again.AircraftLoaded_cai(folder / "Test.acf", "Test");
    Check_cai(!again.Scanning_cai() && again.Controls_cai().size() == 2, "cockpit: the next load comes from the cache");

    // Datarefs that exist now (a plugin's) join the list.
    CommandList live;
    live.Add_cai(CommandInfo{"toliss/apu/master", "made by Toliss", "int", true});
    live.Add_cai(CommandInfo{"sim/cockpit2/switches/landing_lights_on", "", "int", true});
    LookupIndex withLive;
    withLive.Build_cai(LookupKind::Dataref, drefs, {}, &live);
    const int apu = withLive.Find_cai("toliss/apu/master");
    Check_cai(withLive.All_cai().size() == 4 && apu >= 0 && withLive.All_cai()[static_cast<std::size_t>(apu)].live
                  && withLive.Search_cai("toliss", 5).total == 1,
              "lookup: a plugin's dataref added once (not twice when also in DataRefs.txt)");
    using sl::events::LookupSource;
    Check_cai(withLive.Search_cai("", 50, LookupSource::Plugins).total == 1 && withLive.Search_cai("", 50, LookupSource::All).total == 0
                  && withLive.Search_cai("engine", 50, LookupSource::All, true).total == 0
                  && withLive.Search_cai("engine", 50, LookupSource::All, false).total == 1
                  && withLive.Search_cai("lights", 50, LookupSource::Plugins).total == 0,
              "lookup: filters - plugins only, writable only, nothing listed with no words for All");
    const LookupIndex::Result switches = index.Search_cai("switches", 50);
    const std::vector<LookupIndex::Group> groups = index.Group_cai(switches.hits);
    Check_cai(groups.size() == 1 && groups[0].folder == "sim/cockpit2/switches" && groups[0].entries.size() == 3
                  && groups[0].entries.front() == switches.hits.front(),
              "lookup: results grouped by folder, in their order");
    const std::vector<LookupIndex::Group> mixed = withLive.Group_cai(withLive.Search_cai("", 50, LookupSource::XPlane).hits);
    Check_cai(mixed.size() == 2, "lookup: one group per folder");
}

// A slot filled in from a cockpit control.
void TestControlFill_cai()
{
    using namespace sl::shifter;
    using sl::aircraft::Category;
    using sl::aircraft::FoundControl;
    auto lmbda_control = [](const char* type, Category category, std::vector<std::string> params, std::vector<std::string> refs) {
        FoundControl c;
        c.type = type;
        c.category = category;
        c.params = std::move(params);
        c.refs = std::move(refs);
        return c;
    };
    Action a;
    ControlFill f = FillFromControl_cai(lmbda_control("command_knob", Category::Command, {"hand", "x/up", "x/down"}, {"x/up", "x/down"}), 1, a);
    Check_cai(f.filled && a.kind == ActionKind::Command && a.press == Press::Repeat && f.partner == "x/up", "fill: a command knob repeats, its other way offered");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("command", Category::Command, {"hand", "x/beacon"}, {"x/beacon"}), 0, a);
    Check_cai(f.filled && a.press == Press::Tap && f.partner.empty(), "fill: a command button taps");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("toggle", Category::Dataref, {"hand", "1", "0", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.mode == DrefMode::Cycle && a.values == std::vector<double>{1.0, 0.0}, "fill: a toggle cycles on, off");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("radio", Category::Dataref, {"hand", "2", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.mode == DrefMode::Set && a.values == std::vector<double>{2.0}, "fill: a radio sets its value");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("push", Category::Dataref, {"hand", "1", "0", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.mode == DrefMode::Hold && a.values == std::vector<double>{1.0, 0.0}, "fill: a push button holds");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("wrap", Category::Dataref, {"hand", "5", "5", "360", "0", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.mode == DrefMode::Step && a.step == 5.0 && a.min == 0.0 && a.max == 360.0 && a.wrap, "fill: a wrap knob steps and wraps");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("axis_knob", Category::Dataref, {"hand", "0", "1", "0.1", "0.1", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.mode == DrefMode::Step && std::abs(a.step - 0.1) < 1e-6 && a.max == 1.0 && !a.wrap, "fill: an axis knob steps its click");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("drag_xy", Category::Dataref, {"hand", "1", "1", "0", "1", "-50", "50", "dx", "dy"}, {"dx", "dy"}), 1, a);
    Check_cai(f.filled && a.min == -50.0 && a.max == 50.0 && a.step == 10.0, "fill: drag_xy's second dataref takes its own range");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("drag_axis", Category::Dataref, {"hand", "0", "1", "0", "0", "3", "d"}, {"d"}), 0, a);
    Check_cai(f.filled && a.step == 1.0 && a.max == 3.0, "fill: a small whole range steps by 1");
    a = Action{};
    f = FillFromControl_cai(lmbda_control("my_custom", Category::Dataref, {"hand", "d"}, {"d"}), 0, a);
    Check_cai(!f.filled, "fill: a custom type gives the name only");

    // Hold is kept in the profile file and shown.
    ButtonProfile p;
    p.name = "hold";
    p.EnsureOneSet_cai();
    Action& h = p.sets[0].slots[2];
    h.kind = ActionKind::Dataref;
    h.dataref = "sim/x";
    h.mode = DrefMode::Hold;
    h.values = {1.0, 0.0};
    ButtonProfile back;
    std::string error;
    Check_cai(ButtonStore::FromJson_cai(ButtonStore::ToJson_cai(p), back, error) && back.sets[0].slots[2].mode == DrefMode::Hold
                  && back.sets[0].slots[2].values.size() == 2 && ActionSummary_cai(h) == "sim/x hold 1, release 0",
              "buttons: a dataref Hold saved, read back and shown");
}

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i)
        gQuiet = gQuiet || std::strcmp(argv[i], "--quiet") == 0;
    const std::filesystem::path out = std::filesystem::current_path() / "sl_profile_test_out";
    std::error_code ec;
    std::filesystem::remove_all(out, ec);
    sl::log::SetMirrorSink_cai(Print_cai);
    sl::log::SetMirrorLevel_cai(sl::log::Level::Warning);
    sl::log::Init_cai("sl_profile_test", std::filesystem::current_path());

    TestMath_cai();
    TestProfiles_cai(out / "profiles");
    TestSettings_cai();
    TestEvents_cai();
    TestLayers_cai();
    TestButtons_cai();
    TestCockpit_cai(out / "aircraft");
    TestControlFill_cai();

    sl::log::Shutdown_cai();
    std::filesystem::remove_all(out, ec);
    std::printf("sl_profile_test: %d passed, %d failed\n", gPassed, gFailed);
    return gFailed == 0 ? 0 : 1;
}
