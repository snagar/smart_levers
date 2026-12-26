// smart_levers - Button Shifter: runs the button actions (X-Plane side)

#include "shifter/engine/ButtonRunner.h"

#include <algorithm>
#include <cmath>

#include "fmt/format.h"
#include "XPLMProcessing.h"

#include "core/log/Log.h"
#include "shifter/engine/ActionLogic.h"
#include "shifter/model/ButtonProfileSet.h"

namespace sl::shifter {

namespace {

// The C callback of every command: hands it to its runner.
int CommandHandler_cai(XPLMCommandRef, XPLMCommandPhase phase, void* refcon)
{
    const auto* command = static_cast<const ButtonRunner::Command*>(refcon);
    if (command && command->runner)
        command->runner->OnCommand_cai(*command, phase);
    return 0;   // consumed
}

// smart_levers/set/current.
int SetDataref_cai(void* refcon)
{
    const auto* runner = static_cast<const ButtonRunner*>(refcon);
    return runner ? runner->Set_cai() : 1;
}

// The number of sets in use (1 when no profile).
int SetCount_cai(const ButtonProfileSet& profiles)
{
    const ButtonProfile* p = profiles.Active_cai();
    return p ? std::max(1, static_cast<int>(p->sets.size())) : 1;
}

} // namespace

ButtonRunner::ButtonRunner(ButtonProfileSet& profiles) : mProfiles(profiles)
{
}

ButtonRunner::~ButtonRunner()
{
    StopAll_cai();
    Unregister_cai();
}

// Makes the commands and the dataref.
void ButtonRunner::Register_cai()
{
    if (!mCommands.empty())
        return;
    mCommands.reserve(kSlots + 2 + 2 * kMaxSets);   // refcons point into it: no reallocation
    auto lmbda_make = [this](const std::string& name, const std::string& desc, int kind, int number) {
        mCommands.push_back(Command{this, XPLMCreateCommand(name.c_str(), desc.c_str()), kind, number});
        XPLMRegisterCommandHandler(mCommands.back().ref, CommandHandler_cai, 1, &mCommands.back());
    };
    for (int s = 1; s <= kSlots; ++s)
        lmbda_make(fmt::format("smart_levers/button/{:02}", s), fmt::format("Smart Levers buttons: slot {:02} (bind a hardware button)", s), 1, s);
    lmbda_make("smart_levers/set/next", "Smart Levers buttons: next set (round)", 2, 0);
    lmbda_make("smart_levers/set/previous", "Smart Levers buttons: previous set (round)", 3, 0);
    for (int s = 1; s <= kMaxSets; ++s)
        lmbda_make(fmt::format("smart_levers/set/set_{}", s), fmt::format("Smart Levers buttons: set {}", s), 4, s);
    for (int s = 1; s <= kMaxSets; ++s)
        lmbda_make(fmt::format("smart_levers/set/hold_{}", s), fmt::format("Smart Levers buttons: set {} while held, then back", s), 5, s);
    mSetRef = XPLMRegisterDataAccessor("smart_levers/set/current", xplmType_Int, 0, SetDataref_cai, nullptr, nullptr, nullptr,
                                       nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, this, nullptr);
}

// Takes the commands and the dataref away.
void ButtonRunner::Unregister_cai()
{
    for (Command& command : mCommands)
        XPLMUnregisterCommandHandler(command.ref, CommandHandler_cai, 1, &command);
    mCommands.clear();
    if (mSetRef) {
        XPLMUnregisterDataAccessor(mSetRef);
        mSetRef = nullptr;
    }
}

// The set in use.
int ButtonRunner::Set_cai() const
{
    return std::clamp(mShift.Layer_cai(), 1, SetCount_cai(mProfiles));
}

// Ends whatever is held.
void ButtonRunner::StopAll_cai()
{
    for (std::size_t slot = 0; slot < mHeld.size(); ++slot)
        Release_cai(slot);
}

// Every frame.
void ButtonRunner::Tick_cai(double now)
{
    const void* profile = mProfiles.Active_cai();
    if (profile != mProfileSeen) {                      // another profile (or none): its own cycles, set 1
        StopAll_cai();
        mShift.Reset_cai();
        mCycle.clear();
        mProfileSeen = profile;
    }
    mShift.Clamp_cai(SetCount_cai(mProfiles));
    for (std::size_t slot = 0; slot < mHeld.size(); ++slot) {
        Held& held = mHeld[slot];
        if (held.repeat && held.ref && now >= held.next) {
            XPLMCommandOnce(held.ref);
            held.next = now + RepeatInterval_cai(now - held.since);
        }
        if (held.drefHold && held.releaseAt > 0.0 && now >= held.releaseAt)
            Release_cai(slot);                          // a Test of a dataref Hold
    }
}

// Ends what a slot holds.
void ButtonRunner::Release_cai(std::size_t slot)
{
    Held& held = mHeld[slot];
    if (held.hold && held.ref)
        XPLMCommandEnd(held.ref);
    if (held.drefHold) {
        const Held was = held;
        held = Held{};
        RunDataref_cai(was.setIndex, static_cast<int>(slot) + 1, was.action, true);
        return;
    }
    held = Held{};
}

// A press or release of one of our commands.
void ButtonRunner::OnCommand_cai(const Command& command, XPLMCommandPhase phase)
{
    const int sets = SetCount_cai(mProfiles);
    const int before = Set_cai();
    switch (command.kind) {
        case 1: {   // a slot
            const std::size_t slot = static_cast<std::size_t>(command.number - 1);
            if (phase == xplm_CommandBegin) {
                mLastSlot = command.number;
                mLastSlotAt = XPLMGetElapsedTime();
                const ButtonProfile* p = mProfiles.Active_cai();
                if (p && !p->sets.empty()) {
                    const int set = Set_cai() - 1;
                    Press_cai(set, command.number, p->sets[static_cast<std::size_t>(set)].slots[slot], false);
                }
            } else if (phase == xplm_CommandEnd) {
                if (mHeld[slot].releaseAt <= 0.0)
                    Release_cai(slot);                  // what this press started, whatever the set is now
            }
            break;
        }
        case 2: if (phase == xplm_CommandBegin) mShift.Next_cai(sets); break;
        case 3: if (phase == xplm_CommandBegin) mShift.Previous_cai(sets); break;
        case 4: if (phase == xplm_CommandBegin) mShift.Set_cai(command.number, sets); break;
        case 5:
            if (phase == xplm_CommandBegin)
                mShift.HoldBegin_cai(command.number, sets);
            else if (phase == xplm_CommandEnd)
                mShift.HoldEnd_cai(command.number);
            break;
        default: break;
    }
    if (Set_cai() != before) {
        const ButtonProfile* p = mProfiles.Active_cai();
        const int set = Set_cai();
        LOG_INFO("buttons: set {} of {}{}", set, sets,
                 p && set <= static_cast<int>(p->sets.size()) ? fmt::format(" ({})", p->sets[static_cast<std::size_t>(set - 1)].name) : std::string());
    }
}

// Runs `action` for `slot` (1-based).
void ButtonRunner::Press_cai(int setIndex, int slot, const Action& action, bool test)
{
    Held& held = mHeld[static_cast<std::size_t>(slot - 1)];
    if (action.kind == ActionKind::Command) {
        XPLMCommandRef ref = FindCommand_cai(action.command);
        if (!ref) {
            LOG_WARN("buttons: slot {:02}: X-Plane does not know the command \"{}\"", slot, action.command);
            return;
        }
        if (test || action.press == Press::Tap) {
            XPLMCommandOnce(ref);
        } else if (action.press == Press::Repeat) {
            XPLMCommandOnce(ref);
            const double now = XPLMGetElapsedTime();
            held = Held{};
            held.ref = ref;
            held.repeat = true;
            held.since = now;
            held.next = now + RepeatInterval_cai(0.0);
        } else {
            XPLMCommandBegin(ref);
            held = Held{};
            held.ref = ref;
            held.hold = true;
            held.since = XPLMGetElapsedTime();
        }
        LOG_DEBUG("buttons: slot {:02} > {} ({})", slot, action.command, test ? "test" : PressName_cai(action.press));
    } else if (action.kind == ActionKind::Dataref) {
        Release_cai(static_cast<std::size_t>(slot - 1)); // a Hold still down (a Test)
        RunDataref_cai(setIndex, slot, action);
        if (action.mode == DrefMode::Hold) {               // the release value when the button is let go
            held = Held{};
            held.drefHold = true;
            held.action = action;
            held.setIndex = setIndex;
            held.since = XPLMGetElapsedTime();
            held.releaseAt = test ? held.since + 0.3 : 0.0; // a Test is let go by itself
        }
    }
}

// Writes a dataref action.
void ButtonRunner::RunDataref_cai(int setIndex, int slot, const Action& action, bool release)
{
    XPLMDataRef ref = FindDataref_cai(action.dataref);
    if (!ref) {
        LOG_WARN("buttons: slot {:02}: X-Plane does not know the dataref \"{}\"", slot, action.dataref);
        return;
    }
    if (!XPLMCanWriteDataRef(ref)) {
        LOG_WARN("buttons: slot {:02}: the dataref \"{}\" cannot be written", slot, action.dataref);
        return;
    }
    const XPLMDataTypeID types = XPLMGetDataRefTypes(ref);
    const bool isArray = (types & (xplmType_FloatArray | xplmType_IntArray)) != 0 && (types & (xplmType_Int | xplmType_Float | xplmType_Double)) == 0;
    // The value now (the first element asked for), to step from.
    auto lmbda_read = [&]() -> double {
        if (isArray) {
            const int at = std::max(0, action.index);
            if (types & xplmType_FloatArray) {
                float v = 0.0f;
                XPLMGetDatavf(ref, &v, at, 1);
                return v;
            }
            int v = 0;
            XPLMGetDatavi(ref, &v, at, 1);
            return v;
        }
        if (types & xplmType_Double)
            return XPLMGetDatad(ref);
        if (types & xplmType_Float)
            return XPLMGetDataf(ref);
        return XPLMGetDatai(ref);
    };
    double value = 0.0;
    switch (action.mode) {
        case DrefMode::Set:   value = action.values.empty() ? 0.0 : action.values.front(); break;
        case DrefMode::Cycle: value = CycleNext_cai(action.values, mCycle[setIndex * kSlots + slot], lmbda_read()); break;
        case DrefMode::Step:  value = StepValue_cai(lmbda_read(), action.step, action.min, action.max, action.wrap); break;
        case DrefMode::Hold:
            value = release ? (action.values.size() < 2 ? 0.0 : action.values[1]) : (action.values.empty() ? 1.0 : action.values[0]);
            break;
    }
    // Write it: a plain dataref (double, float or int: whatever it offers), or an element of an array, or all of them.
    if (isArray) {
        const bool floats = (types & xplmType_FloatArray) != 0;
        const int count = floats ? XPLMGetDatavf(ref, nullptr, 0, 0) : XPLMGetDatavi(ref, nullptr, 0, 0);
        const int from = action.index >= 0 ? action.index : 0;
        const int n = action.index >= 0 ? 1 : count;
        if (from >= count || n <= 0)
            return;
        if (floats) {
            std::vector<float> v(static_cast<std::size_t>(n), static_cast<float>(value));
            XPLMSetDatavf(ref, v.data(), from, n);
        } else {
            std::vector<int> v(static_cast<std::size_t>(n), static_cast<int>(std::lround(value)));
            XPLMSetDatavi(ref, v.data(), from, n);
        }
    } else if (types & xplmType_Double) {
        XPLMSetDatad(ref, value);
    } else if (types & xplmType_Float) {
        XPLMSetDataf(ref, static_cast<float>(value));
    } else if (types & xplmType_Int) {
        XPLMSetDatai(ref, static_cast<int>(std::lround(value)));
    }
    LOG_DEBUG("buttons: slot {:02} > {}{} = {}", slot, action.dataref, action.index >= 0 ? fmt::format("[{}]", action.index) : std::string(), value);
}

// Runs a slot's action once, as a tap.
void ButtonRunner::Test_cai(int setIndex, int slot)
{
    const ButtonProfile* p = mProfiles.Active_cai();
    if (!p || setIndex < 0 || setIndex >= static_cast<int>(p->sets.size()) || slot < 1 || slot > kSlots)
        return;
    Press_cai(setIndex, slot, p->sets[static_cast<std::size_t>(setIndex)].slots[static_cast<std::size_t>(slot - 1)], true);
}

// True while a slot's Repeat or Hold runs.
bool ButtonRunner::IsHeld_cai(int slot) const
{
    if (slot < 1 || slot > kSlots)
        return false;
    const Held& held = mHeld[static_cast<std::size_t>(slot - 1)];
    return held.ref != nullptr || held.drefHold;
}

// What X-Plane says about a dataref.
ButtonRunner::DatarefInfo ButtonRunner::DatarefInfo_cai(const std::string& name, int index)
{
    DatarefInfo info;
    XPLMDataRef ref = FindDataref_cai(name);
    if (!ref)
        return info;
    info.known = true;
    info.writable = XPLMCanWriteDataRef(ref) != 0;
    const XPLMDataTypeID types = XPLMGetDataRefTypes(ref);
    info.array = (types & (xplmType_FloatArray | xplmType_IntArray)) != 0 && (types & (xplmType_Int | xplmType_Float | xplmType_Double)) == 0;
    if (info.array) {
        const bool floats = (types & xplmType_FloatArray) != 0;
        info.count = floats ? XPLMGetDatavf(ref, nullptr, 0, 0) : XPLMGetDatavi(ref, nullptr, 0, 0);
        info.type = fmt::format("{}[{}]", floats ? "float" : "int", info.count);
        const int at = std::clamp(index, 0, std::max(0, info.count - 1));
        if (info.count > 0 && floats) {
            float v = 0.0f;
            XPLMGetDatavf(ref, &v, at, 1);
            info.value = v;
        } else if (info.count > 0) {
            int v = 0;
            XPLMGetDatavi(ref, &v, at, 1);
            info.value = v;
        }
    } else {
        info.type = (types & xplmType_Double) ? "double" : (types & xplmType_Float) ? "float" : (types & xplmType_Int) ? "int" : "other";
        info.value = (types & xplmType_Double) ? XPLMGetDatad(ref) : (types & xplmType_Float) ? XPLMGetDataf(ref)
                   : (types & xplmType_Int) ? XPLMGetDatai(ref) : 0.0;
    }
    return info;
}

XPLMCommandRef ButtonRunner::FindCommand_cai(const std::string& name)
{
    if (name.empty())
        return nullptr;
    auto it = mCommandRefs.find(name);
    if (it != mCommandRefs.end() && it->second)
        return it->second;
    XPLMCommandRef ref = XPLMFindCommand(name.c_str());   // an aircraft's command may come later: asked again while missing
    mCommandRefs[name] = ref;
    return ref;
}

XPLMDataRef ButtonRunner::FindDataref_cai(const std::string& name)
{
    if (name.empty())
        return nullptr;
    auto it = mDatarefRefs.find(name);
    if (it != mDatarefRefs.end() && it->second)
        return it->second;
    XPLMDataRef ref = XPLMFindDataRef(name.c_str());
    mDatarefRefs[name] = ref;
    return ref;
}

bool ButtonRunner::KnowsCommand_cai(const std::string& name)
{
    return FindCommand_cai(name) != nullptr;
}

bool ButtonRunner::KnowsDataref_cai(const std::string& name)
{
    return FindDataref_cai(name) != nullptr;
}

} // namespace sl::shifter
