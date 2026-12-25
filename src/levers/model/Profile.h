// smart_levers - a profile: a named lever setup that any aircraft can use
//
// Plain data, no X-Plane. ProfileStore reads and writes it as JSON in profiles/.
//
//   Profile
//     usedIn[]       metadata: the aircraft it was used in, and when (not a key)
//     levers[]       a physical axis each, with an internal id ("L1") that never changes
//       mappings[]   what the lever drives: throttle / reverse / prop / mixture, on which engines
//     events[]       commands at a zone of a lever's travel (later build; kept in the file)
//
// Engines are numbered from 1 here and in the file, as the user sees them.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace sl::profile {

// What a mapping drives.
enum class Kind { Throttle, Reverse, Prop, Mixture };

// Where a mapping writes: X-Plane's standard datarefs, or one the user picked (later build).
struct Target {
    bool             custom = false;        // false = X-Plane's standard datarefs for the kind
    std::string      dataref;               // custom: its name
    std::vector<int> index;                 // custom: the array element per engine (same order as the engines)
    float            min = 0.0f;            // custom: the value at 0 % and at 100 %
    float            max = 1.0f;
    bool             alsoStandard = true;   // custom: X-Plane's standard datarefs are written too
};

// One thing a lever drives.
struct Mapping {
    bool             enabled = true;
    Kind             kind = Kind::Throttle;
    std::vector<int> engines;               // 1-based, sorted, no duplicates
    Target           target;
    int              layer = 1;             // the shift layer it works in (1..kMaxLayers)
};

// A physical lever: one joystick axis.
struct Lever {
    std::string          id;                // "L1": never changes, never reused in this profile
    std::string          name;              // what the user calls it
    int                  axis = -1;         // index in sim/joystick/joystick_axis_values; -1 = detached (no axis)
    std::string          device;            // not known to X-Plane's datarefs yet: empty
    bool                 reversed = false;  // the hardware reads backwards: for everything it drives
    float                idleZone = 0.0f;   // dead zone at the idle end (0..0.2): reads 0 % inside it
    float                endZone = 0.0f;    // dead zone at the full end (0..0.2): reads 100 % inside it
    std::vector<Mapping> mappings;
};

// A command at a zone of a lever's travel (the Events step; later build).
enum class Direction { Forward, Backward, Either };
enum class FireMode { Once, Repeat, Hold };
inline constexpr int kMaxEventsPerLever = 6;
inline constexpr int kMaxLayers = 4;           // shift layers in a profile

struct Event {
    bool        enabled = true;
    std::string lever;                      // the lever's id
    float       centre = 0.5f;              // 0..1
    float       left = 0.0f;                // the zone goes this far below the centre (0..0.5)
    float       right = 0.0f;               // and this far above it (both 0: a point)
    int         slot = 0;                   // its number on its lever, 1..kMaxEventsPerLever, kept for good (badge, colour)
    Direction   direction = Direction::Either;
    std::string command;
    FireMode    mode = FireMode::Once;
    float       repeatS = 0.5f;             // FireMode::Repeat
};

// Metadata: an aircraft the profile was used in.
struct UsedIn {
    std::string aircraft;                   // its display name
    std::string acf;                        // path under the X-Plane folder, '/' separators
    std::string last;                       // date, "2026-11-29"
};

struct Profile {
    int                   format = 1;
    std::string           name;
    int                   layers = 1;       // shift layers, 1..kMaxLayers (1: no shift)
    bool                  pickup = true;    // after a shift, a cockpit lever waits until the hardware lever meets it
    bool                  pickupHelper = true;  // a small window shows where to move the levers while they wait (20 s max)
    bool                  layerFlash = true;    // after a shift with nothing to pick up: "Layer N" for 2 s
    int                   nextLeverId = 1;  // the number of the next "L<n>"
    std::vector<UsedIn>   usedIn;
    std::vector<Lever>    levers;
    std::vector<Event>    events;

    // The lowest slot free on lever `leverId` (0: all kMaxEventsPerLever are used).
    int FreeEventSlot_cai(const std::string& leverId) const;
    // Gives every event without a slot (or with one taken twice on its lever) the lowest free one.
    void FixEventSlots_cai();
    std::filesystem::path file;             // where it was read from / is saved to (not in the JSON)

    // A new lever with the next id, appended; returns it.
    Lever& AddLever_cai(const std::string& name, int axis);
    // The lever with `id`, or nullptr.
    Lever* FindLever_cai(const std::string& id);
    const Lever* FindLever_cai(const std::string& id) const;
    // Takes the axis away from the lever with `id` (axis -1): it keeps its name, mappings and events,
    // drives nothing, and a new axis can be given to it later.
    void DetachLever_cai(const std::string& id);
    // Deletes the lever with `id` for good; its events stay, switched off ("lever missing").
    void RemoveLever_cai(const std::string& id);
    // The lever (with an axis) that reads `axis`, or nullptr.
    const Lever* LeverOnAxis_cai(int axis) const;
    // True when a lever other than `exceptId` is called `leverName` (any case).
    bool LeverNameTaken_cai(const std::string& leverName, const std::string& exceptId = {}) const;
    // The number of levers that have an axis.
    int AttachedLevers_cai() const;
    // Notes that the profile was used in `aircraft` today (newest first).
    void NoteUsedIn_cai(const std::string& aircraft, const std::string& acf, const std::string& date);
    // True when the profile was used in `acf` before.
    bool WasUsedIn_cai(const std::string& acf) const;
    // Turns every mapping of every lever on or off.
    void SetAllMappings_cai(bool on);
    // The number of mappings that are on and drive at least one engine.
    int ActiveMappings_cai() const;
};

// "throttle", "reverse", "prop", "mixture".
const char* KindName_cai(Kind kind);
// The kind for a name; false when unknown.
bool KindFromName_cai(const std::string& name, Kind& kind);
// "forward" / "backward" / "either".
const char* DirectionName_cai(Direction direction);
// "once" / "repeat" / "hold".
const char* FireModeName_cai(FireMode mode);

} // namespace sl::profile
