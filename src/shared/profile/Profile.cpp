// smart_levers - a profile: a named lever setup that any aircraft can use

#include "shared/profile/Profile.h"

#include <algorithm>
#include <cctype>

#include "fmt/format.h"

namespace sl::profile {

// A new lever with the next id.
Lever& Profile::AddLever_cai(const std::string& leverName, int axis)
{
    Lever lever;
    lever.id = fmt::format("L{}", nextLeverId++);
    lever.name = leverName;
    lever.axis = axis;
    levers.push_back(std::move(lever));
    return levers.back();
}

// The lever with `id`.
Lever* Profile::FindLever_cai(const std::string& id)
{
    auto lmbda_isId = [&id](const Lever& l) { return l.id == id; };
    auto it = std::find_if(levers.begin(), levers.end(), lmbda_isId);
    return it == levers.end() ? nullptr : &*it;
}

// The lever with `id` (const).
const Lever* Profile::FindLever_cai(const std::string& id) const
{
    auto lmbda_isId = [&id](const Lever& l) { return l.id == id; };
    auto it = std::find_if(levers.begin(), levers.end(), lmbda_isId);
    return it == levers.end() ? nullptr : &*it;
}

// Takes the axis away; everything else stays.
void Profile::DetachLever_cai(const std::string& id)
{
    if (Lever* lever = FindLever_cai(id))
        lever->axis = -1;
}

// The lever that reads `axis`.
const Lever* Profile::LeverOnAxis_cai(int axis) const
{
    if (axis < 0)
        return nullptr;
    auto lmbda_onAxis = [axis](const Lever& l) { return l.axis == axis; };
    auto it = std::find_if(levers.begin(), levers.end(), lmbda_onAxis);
    return it == levers.end() ? nullptr : &*it;
}

// True when another lever has `name`.
bool Profile::LeverNameTaken_cai(const std::string& leverName, const std::string& exceptId) const
{
    auto lmbda_lower = [](std::string text) {
        for (char& ch : text)
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return text;
    };
    const std::string wanted = lmbda_lower(leverName);
    auto lmbda_same = [&](const Lever& l) { return l.id != exceptId && lmbda_lower(l.name) == wanted; };
    return std::any_of(levers.begin(), levers.end(), lmbda_same);
}

// Levers with an axis.
int Profile::AttachedLevers_cai() const
{
    auto lmbda_attached = [](const Lever& l) { return l.axis >= 0; };
    return static_cast<int>(std::count_if(levers.begin(), levers.end(), lmbda_attached));
}

// Deletes a lever; its events are switched off.
void Profile::RemoveLever_cai(const std::string& id)
{
    auto lmbda_isId = [&id](const Lever& l) { return l.id == id; };
    std::erase_if(levers, lmbda_isId);
    for (Event& event : events)
        if (event.lever == id)
            event.enabled = false;
}

// Notes the aircraft, newest first, once each.
void Profile::NoteUsedIn_cai(const std::string& aircraft, const std::string& acf, const std::string& date)
{
    auto lmbda_isAcf = [&acf](const UsedIn& u) { return u.acf == acf; };
    std::erase_if(usedIn, lmbda_isAcf);
    usedIn.insert(usedIn.begin(), UsedIn{aircraft, acf, date});
}

// True when used in `acf` before.
bool Profile::WasUsedIn_cai(const std::string& acf) const
{
    auto lmbda_isAcf = [&acf](const UsedIn& u) { return u.acf == acf; };
    return std::any_of(usedIn.begin(), usedIn.end(), lmbda_isAcf);
}

// Every mapping on or off.
void Profile::SetAllMappings_cai(bool on)
{
    for (Lever& lever : levers)
        for (Mapping& mapping : lever.mappings)
            mapping.enabled = on;
}

// Mappings that are on and drive an engine.
int Profile::ActiveMappings_cai() const
{
    int count = 0;
    for (const Lever& lever : levers)
        for (const Mapping& mapping : lever.mappings)
            count += mapping.enabled && !mapping.engines.empty() ? 1 : 0;
    return count;
}

// The kind's name in the file.
const char* KindName_cai(Kind kind)
{
    switch (kind) {
        case Kind::Throttle: return "throttle";
        case Kind::Reverse:  return "reverse";
        case Kind::Prop:     return "prop";
        case Kind::Mixture:  return "mixture";
    }
    return "throttle";
}

// The kind for a name.
bool KindFromName_cai(const std::string& name, Kind& kind)
{
    for (Kind k : {Kind::Throttle, Kind::Reverse, Kind::Prop, Kind::Mixture}) {
        if (name == KindName_cai(k)) {
            kind = k;
            return true;
        }
    }
    return false;
}

// The direction's name in the file.
const char* DirectionName_cai(Direction direction)
{
    switch (direction) {
        case Direction::Forward:  return "forward";
        case Direction::Backward: return "backward";
        case Direction::Either:   return "either";
    }
    return "either";
}

// The fire mode's name in the file.
const char* FireModeName_cai(FireMode mode)
{
    switch (mode) {
        case FireMode::Once:   return "once";
        case FireMode::Repeat: return "repeat";
        case FireMode::Hold:   return "hold";
    }
    return "once";
}

// The lowest slot free on lever `leverId`.
int Profile::FreeEventSlot_cai(const std::string& leverId) const
{
    for (int slot = 1; slot <= kMaxEventsPerLever; ++slot)
        if (std::none_of(events.begin(), events.end(), [&](const Event& e) { return e.lever == leverId && e.slot == slot; }))
            return slot;
    return 0;
}

// Gives every event without a slot (or a slot taken twice) the lowest free one, in file order.
void Profile::FixEventSlots_cai()
{
    for (std::size_t i = 0; i < events.size(); ++i) {
        Event& e = events[i];
        const bool taken = std::any_of(events.begin(), events.begin() + static_cast<long>(i),
                                       [&](const Event& other) { return other.lever == e.lever && other.slot == e.slot; });
        if (e.slot < 1 || e.slot > kMaxEventsPerLever || taken) {
            e.slot = 0;
            e.slot = FreeEventSlot_cai(e.lever);           // 0 when its lever has 6 already: kept, no badge number
        }
    }
}

} // namespace sl::profile
