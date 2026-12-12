// smart_levers - runs the profile's lever events every frame

#include "shared/engine/EventRunner.h"

#include "XPLMProcessing.h"

#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"

namespace sl::engine {

namespace {

// True when two events are the same event (what the runner keeps state for).
bool Same_cai(const profile::Event& a, const profile::Event& b)
{
    return a.enabled == b.enabled && a.lever == b.lever && a.centre == b.centre && a.left == b.left && a.right == b.right && a.direction == b.direction
           && a.command == b.command && a.mode == b.mode && a.repeatS == b.repeatS;
}

} // namespace

EventRunner::~EventRunner()
{
    Stop_cai("the runner was removed");
}

// The command named `name`.
XPLMCommandRef EventRunner::Find_cai(const std::string& name)
{
    if (name.empty())
        return nullptr;
    auto it = mRefs.find(name);
    if (it != mRefs.end() && it->second)
        return it->second;
    XPLMCommandRef ref = XPLMFindCommand(name.c_str());   // an aircraft's command may appear later: asked again while missing
    mRefs[name] = ref;
    return ref;
}

// When event `index` fired last.
double EventRunner::LastFired_cai(std::size_t index) const
{
    return index < mFired.size() ? mFired[index] : -1.0;
}

// Runs `step`.
void EventRunner::Run_cai(const profile::Event& event, std::size_t index, const events::EventStep& step)
{
    if (!step.once && !step.begin && !step.end)
        return;
    XPLMCommandRef ref = Find_cai(event.command);
    if (!ref) {
        if (step.once || step.begin)
            LOG_WARN("event {}: command \"{}\" is not known to X-Plane - not run", index + 1, event.command);
        return;
    }
    if (step.once)
        XPLMCommandOnce(ref);
    if (step.begin)
        XPLMCommandBegin(ref);
    if (step.end)
        XPLMCommandEnd(ref);
    if (step.once || step.begin) {
        if (index < mFired.size())
            mFired[index] = XPLMGetElapsedTime();
        LOG_DEBUG("event {}: {} {}", index + 1, step.begin ? "begin" : "once", event.command);
    }
}

// Ends every held command.
void EventRunner::Stop_cai(const char* why)
{
    bool any = false;
    for (std::size_t i = 0; i < mStates.size() && i < mEvents.size(); ++i) {
        const events::EventStep step = events::Stop_cai(mEvents[i], mStates[i]);
        any = any || step.end;
        Run_cai(mEvents[i], i, step);
    }
    if (any)
        LOG_INFO("events stopped ({}): held commands ended", why);
    mStates.clear();
    mEvents.clear();
    mProfile = nullptr;
}

// Every frame.
void EventRunner::Tick_cai(const profile::Profile* profile, const std::vector<float>& axes, bool run, int layer)
{
    if (!run || !profile || layer != 1) {
        if (!mStates.empty())
            Stop_cai(!run ? "paused or not confirmed" : !profile ? "no profile" : "shift layer 2+: events fire in layer 1 only");
        return;
    }
    if (profile != mProfile || profile->events.size() != mEvents.size()) {
        Stop_cai("the events changed");
        mProfile = profile;
        mEvents = profile->events;
        mStates.assign(mEvents.size(), events::EventState{});
        mFired.assign(mEvents.size(), -1.0);
    }
    const double now = XPLMGetElapsedTime();
    for (std::size_t i = 0; i < mEvents.size(); ++i) {
        const profile::Event& event = profile->events[i];
        if (!Same_cai(event, mEvents[i])) {               // edited: end what it held, start again from here
            Run_cai(mEvents[i], i, events::Stop_cai(mEvents[i], mStates[i]));
            mEvents[i] = event;
        }
        const profile::Lever* lever = profile->FindLever_cai(event.lever);
        if (!event.enabled || event.command.empty() || event.command == "sim/none/none" || !lever || lever->axis < 0 || lever->axis >= static_cast<int>(axes.size())) {
            Run_cai(event, i, events::Stop_cai(event, mStates[i]));   // off, or no lever: nothing held
            continue;
        }
        const float position = levers::LeverPosition_cai(*lever, axes[static_cast<std::size_t>(lever->axis)]);
        Run_cai(event, i, events::Step_cai(event, mStates[i], position, now));
    }
}

} // namespace sl::engine
