// smart_levers - Button Shifter: runs the button actions (X-Plane side)
//
// Makes the plugin's commands once, at plugin start:
//   smart_levers/button/01..16          the slots - bind hardware buttons to them in X-Plane
//   smart_levers/set/next, previous     the next / previous set (round)
//   smart_levers/set/set_1..20          straight to a set
//   smart_levers/set/hold_1..20         that set while the button is held, then back
// and the dataref smart_levers/set/current (int, read-only: the set in use, 1-based).
// A slot press runs the action of the set in use in the button profile in use: a command (tap / repeat while
// held, faster and faster / hold: begin and end), or a dataref (set / cycle / step; an array element or all).
// A held command is ended by its own release, even if the set changed meanwhile. Always starts in set 1.

#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

#include "XPLMDataAccess.h"
#include "XPLMUtilities.h"

#include "core/shift/Shift.h"
#include "shifter/model/ButtonProfile.h"

namespace sl::shifter {

class ButtonProfileSet;

class ButtonRunner {
public:
    explicit ButtonRunner(ButtonProfileSet& profiles);
    ~ButtonRunner();
    ButtonRunner(const ButtonRunner&) = delete;
    ButtonRunner& operator=(const ButtonRunner&) = delete;

    // Makes the commands and the dataref (once, at plugin start) / takes them away (plugin stop).
    void Register_cai();
    void Unregister_cai();
    // Every frame: the repeats of held buttons; a new profile starts in set 1.
    void Tick_cai(double now);
    // Ends whatever is held (pause, plugin disabled).
    void StopAll_cai();
    // Every cycle starts again at its first value (the sets were moved or deleted).
    void ResetCycles_cai() { mCycle.clear(); }
    // The set in use (1-based, inside the profile's sets) and the shift that moves it.
    int Set_cai() const;
    Shift& Shift_cai() { return mShift; }
    // The last slot pressed (1-based, 0: none yet) and when (X-Plane's elapsed time): "Find my button".
    int LastSlot_cai() const { return mLastSlot; }
    double LastSlotAt_cai() const { return mLastSlotAt; }
    // Runs slot `slot`'s action of set `setIndex` (0-based) once, as a tap (the Test button).
    void Test_cai(int setIndex, int slot);
    // True while slot `slot`'s button is held with a Repeat or Hold running.
    bool IsHeld_cai(int slot) const;
    // What X-Plane says about dataref `name` now.
    struct DatarefInfo {
        bool known = false;
        bool writable = false;
        bool array = false;
        int  count = 0;                 // an array's size
        std::string type;               // "float", "int[16]"
        double value = 0.0;             // its value now (an array: element `index`, or the first)
    };
    DatarefInfo DatarefInfo_cai(const std::string& name, int index = -1);
    // True when X-Plane knows command / dataref `name` now.
    bool KnowsCommand_cai(const std::string& name);
    bool KnowsDataref_cai(const std::string& name);

    // The command handlers' refcon (public for the C callbacks).
    struct Command {
        ButtonRunner*  runner = nullptr;
        XPLMCommandRef ref = nullptr;
        int            kind = 0;        // 1 slot, 2 next, 3 previous, 4 set, 5 hold
        int            number = 0;      // the slot (1..16) or the set (1..20)
    };
    // A press (begin) or release (end) of one of our commands.
    void OnCommand_cai(const Command& command, XPLMCommandPhase phase);

private:
    // Runs `action` for slot `slot` (a press); `test`: once, as a tap.
    void Press_cai(int setIndex, int slot, const Action& action, bool test);
    // Writes a dataref action.
    // `release`: a Hold's release (its second value).
    void RunDataref_cai(int setIndex, int slot, const Action& action, bool release = false);
    // Ends what slot `slot` (0-based) holds: a command's end, a dataref's release value.
    void Release_cai(std::size_t slot);
    XPLMCommandRef FindCommand_cai(const std::string& name);
    XPLMDataRef FindDataref_cai(const std::string& name);

    ButtonProfileSet&                               mProfiles;
    Shift                                           mShift;
    const void*                                     mProfileSeen = nullptr;   // a new profile: back to set 1
    std::vector<Command>                            mCommands;                // never moved after Register_cai
    XPLMDataRef                                     mSetRef = nullptr;
    std::unordered_map<std::string, XPLMCommandRef> mCommandRefs;
    std::unordered_map<std::string, XPLMDataRef>    mDatarefRefs;
    std::unordered_map<int, int>                    mCycle;                   // (set, slot) -> where its cycle is
    // Per slot: what its press started (to end it on release).
    struct Held {
        XPLMCommandRef ref = nullptr;
        bool           repeat = false;  // Repeat: runs again in Tick_cai
        bool           hold = false;    // Hold: XPLMCommandEnd on release
        double         since = 0.0;
        double         next = 0.0;
        bool           drefHold = false;// a dataref Hold: `action`'s release value on release
        Action         action;          // the dataref Hold's action (the set may change while held)
        int            setIndex = 0;
        double         releaseAt = 0.0; // Test of a dataref Hold: released by itself at this time
    };
    std::array<Held, kSlots>                        mHeld{};
    int                                             mLastSlot = 0;
    double                                          mLastSlotAt = 0.0;
};

} // namespace sl::shifter
