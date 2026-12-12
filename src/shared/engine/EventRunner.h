// smart_levers - runs the profile's lever events every frame: X-Plane commands once, repeated or held
//
// Each event's state (shared/events/EventLogic) is kept by its index in the profile. While the profile runs
// (not paused, confirmed for this aircraft) the levers' positions go through EventLogic and the result becomes
// XPLMCommandOnce / XPLMCommandBegin / XPLMCommandEnd. When it stops - paused, the profile changed, an event
// switched off, its lever detached, the plugin disabled - every held command is ended, so none stays held.
// Command refs are looked up by name once and kept.

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "XPLMUtilities.h"

#include "shared/events/EventLogic.h"
#include "shared/profile/Profile.h"

namespace sl::engine {

class EventRunner {
public:
    ~EventRunner();

    // Every frame: fires the events of `profile` when `run`, else stops them.
    // Events fire in shift layer 1 only (a lever has other jobs in the other layers): elsewhere they stop.
    void Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run, int layer = 1);
    // Ends every held command and forgets the states. `why` goes to the log.
    void Stop_cai(const char* why);
    // The command named `name` (nullptr when X-Plane does not know it).
    XPLMCommandRef Find_cai(const std::string& name);
    // When event `index` fired last (XPLMGetElapsedTime), -1 = not yet.
    double LastFired_cai(std::size_t index) const;

private:
    // Runs `step` for `event`.
    void Run_cai(const profile::Event& event, std::size_t index, const events::EventStep& step);

    const profile::Profile*                         mProfile = nullptr;   // the states belong to it
    std::vector<profile::Event>                     mEvents;              // a copy, to end what is held when it changes
    std::vector<events::EventState>                 mStates;
    std::vector<double>                             mFired;
    std::unordered_map<std::string, XPLMCommandRef> mRefs;
};

} // namespace sl::engine
