// smart_levers - the lookup list: commands or datarefs from X-Plane's lists and the loaded aircraft's cockpit,
// searched by words and ranked
//
// One entry per name (a dataref written with an element in the cockpit, "fuel_pump_on[1]", is its own entry with
// `index` 1). An entry found in the cockpit has its tooltip as label ("BATTERY 1"); X-Plane's lists give the
// description and, for datarefs, the type and whether it can be written. A command knob's two commands are
// labelled "+" and "-".
// Results are grouped by folder for the finder (Group_cai). Search: every word must be in the label, the name or the description (any case, any order). Ranked: a word in
// the label first, then in the name's last part, then in the name, then in the description; the aircraft's own
// (cockpit) entries a little higher. Datarefs that only exist now (live: made by the aircraft's or another
// plugin) are added too. Plain C++ (no X-Plane, no ImGui).

#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/aircraft/ObjScan.h"
#include "core/commands/CommandList.h"

namespace sl::events {

enum class LookupKind { Command, Dataref };
// Which names a search looks at: all, the cockpit's, X-Plane's lists, the plugins' (datarefs that exist now).
enum class LookupSource { All, Cockpit, XPlane, Plugins };

struct LookupEntry {
    std::string name;               // "sim/cockpit2/switches/fuel_pump_on"
    int         index = -1;         // an array element named in the cockpit ("...[1]"), -1 = none
    std::string label;              // the cockpit's tooltip ("FUEL PUMP 2"), may be empty
    std::string description;        // X-Plane's description
    std::string type;               // datarefs: "float[8]" (from DataRefs.txt)
    bool        writable = true;
    bool        cockpit = false;    // found in the loaded aircraft's cockpit
    bool        xplane = false;     // in X-Plane's list
    int         control = -1;       // the cockpit control it came from (index in the scan's controls)
    int         ref = 0;            // which of the control's names (0 or 1: a knob's + / -)
    bool        live = false;       // only in X-Plane's dataref list of now (an aircraft's or a plugin's)

    // "name" or "name[1]".
    std::string FullName_cai() const;
};

class LookupIndex {
public:
    // Builds the list of `kind` from X-Plane's `list`, the cockpit's `controls` and (datarefs) the ones that exist
    // now (`live`, may be null): a live one not in `list` is added (its description says which plugin made it).
    void Build_cai(LookupKind kind, const CommandList& list, const std::vector<aircraft::FoundControl>& controls,
                   const CommandList* live = nullptr);
    const std::vector<LookupEntry>& All_cai() const { return mEntries; }
    // The entries found in the cockpit, by label then name.
    std::vector<int> Cockpit_cai() const;
    // The entry of "name" or "name[1]" (-1: none).
    int Find_cai(const std::string& fullName) const;

    struct Result {
        std::vector<int> hits;      // best first, at most `max`
        std::size_t      total = 0; // all that match
    };
    // The entries of `source` that match `filter`, ranked; `writableOnly`: no read-only datarefs. With no words:
    // every entry of `source` (nothing for All).
    Result Search_cai(const std::string& filter, std::size_t max, LookupSource source = LookupSource::All,
                      bool writableOnly = false) const;
    // `hits` grouped by folder (the name without its last part: "sim/GPS"), the groups in the order of their best
    // hit, each keeping the hits' order.
    struct Group {
        std::string      folder;
        std::vector<int> entries;
    };
    std::vector<Group> Group_cai(const std::vector<int>& hits) const;

private:
    std::vector<LookupEntry> mEntries;
    std::vector<std::string> mLabel;   // lower case, per entry
    std::vector<std::string> mName;
    std::vector<std::string> mLast;    // the name's last part
    std::vector<std::string> mText;    // the description
    std::unordered_map<std::string, int> mByFull;   // FullName -> entry
};

// "name[2]" -> "name", 2; "name" -> "name", -1.
void SplitIndex_cai(const std::string& fullName, std::string& name, int& index);

} // namespace sl::events
