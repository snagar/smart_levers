// smart_levers - Button Shifter: a button profile - sets of button actions
//
// The user binds hardware buttons once, in X-Plane, to the plugin's slot commands (smart_levers/button/01..16).
// What a slot does depends on the set in use: each set holds an action per slot. Sets are switched by the set
// commands (next / previous / set_N / hold_N). A button profile is not tied to an aircraft (the ini links
// aircraft to profiles). Plain C++ (no X-Plane).

#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace sl::shifter {

inline constexpr int kMaxSets = 20;     // sets in a button profile
inline constexpr int kSlots = 16;       // slots (hardware buttons) per set

enum class ActionKind { None, Command, Dataref };
// A command: Tap (once), Repeat (once, then again while held, faster and faster), Hold (begin / end).
enum class Press { Tap, Repeat, Hold };
// A dataref, on each press: Set (values[0]), Cycle (the next of values), Step (+ step, kept in min..max or wrapped).
enum class DrefMode { Set, Cycle, Step, Hold };   // Hold: values[0] while the button is held, values[1] on release

struct Action {
    ActionKind          kind = ActionKind::None;
    std::string         command;                // ActionKind::Command
    Press               press = Press::Tap;
    std::string         dataref;                // ActionKind::Dataref
    int                 index = -1;             // an array dataref: this element (-1: a plain dataref, or every element)
    DrefMode            mode = DrefMode::Cycle;
    std::vector<double> values;                 // Set / Cycle
    double              step = 1.0;             // Step
    double              min = 0.0;
    double              max = 1.0;
    bool                wrap = false;           // Step: past max goes to min (and back), else it stops at the end
};

struct ButtonSet {
    std::string                 name;           // "HDG", "ALT" (shown on the badge)
    std::array<Action, kSlots>  slots{};
};

struct ButtonProfile {
    std::string            name;
    std::filesystem::path  file;                // its file in profiles/buttons/ (empty = not saved yet)
    std::vector<ButtonSet> sets;                // 1..kMaxSets

    // One set, "Set 1", when there is none.
    void EnsureOneSet_cai();
    // How many slots have an action, over every set.
    int UsedSlots_cai() const;
};

// One line for a slot: "sim/autopilot/heading_up (repeat)", "sim/cockpit/.../mode [2] cycle 0, 1, 2", "" = nothing.
std::string ActionSummary_cai(const Action& action);
// "0, 1, 2.5" / the values typed as "0, 1, 2.5" (commas, semicolons or spaces); false when one is not a number.
std::string FormatValues_cai(const std::vector<double>& values);
bool ParseValues_cai(const std::string& text, std::vector<double>& values);
// "tap", "repeat", "hold" / "set", "cycle", "step", "hold" (also what the JSON files hold).
const char* PressName_cai(Press press);
const char* DrefModeName_cai(DrefMode mode);

} // namespace sl::shifter
