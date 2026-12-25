// smart_levers - the manipulator types file (sl_manip_types.ini)
//
// From Shared Cockpit (same file format, so the two files can be compared and fixes shared).
// Which OBJ manipulator types exist and where their commands / datarefs are. The file ships next to the
// plugin (data/sl_manip_types.ini in the repository); a user's custom_sl_manip_types.ini replaces it when
// present. [local_by_default] is Shared Cockpit's (sharing): read, not used here.
//
// No X-Plane calls here (the scan thread uses the parsed set).

#pragma once

#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sl::aircraft {

// What a manipulator type does.
enum class Category {
    Command,     // runs commands
    Dataref,     // writes datarefs
    CantSync,    // owned by the aircraft (ATTR_manip_device touchscreens)
    NotUsed,     // no control of its own (none, noop, wheel, keyframe)
};

struct ManipTypeDef {
    std::string      type;               // without "ATTR_manip_"
    int              params = 0;         // parameters before the tooltip (cursor included)
    std::vector<int> refs;               // 0-based indexes of the commands / datarefs among them
    Category         category = Category::Command;   // from kind: command, dataref, device = CantSync
};

struct ManipTypeSet {
    std::vector<ManipTypeDef> types;     // file order
    std::set<std::string>     ignored;   // counted as "not used"
    std::vector<std::string>  localWords;   // lower case
    int                       version = 0;
    std::vector<std::string>  problems;  // broken entries (skipped)

    // The definition of `type`, or nullptr.
    const ManipTypeDef* Find_cai(std::string_view type) const;
    // True when a control with these refs and tooltip should start kept local.
    bool LocalByDefault_cai(const std::vector<std::string>& refs, std::string_view tooltip) const;
};

// Parses the file's text. Never fails: broken entries are skipped and listed in `problems`.
ManipTypeSet ParseTypesIni_cai(std::string_view text);

// Reads custom_<name> when it exists in `folder`, else <name>. `usedFile` tells which
// one was read (empty when neither exists).
ManipTypeSet LoadTypesFile_cai(const std::filesystem::path& folder, std::filesystem::path& usedFile);

} // namespace sl::aircraft
