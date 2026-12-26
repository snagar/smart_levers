// smart_levers - the lookup list, drawn: find a command or a dataref by words (shared by Events and Sets)
//
// Inside the caller's panel (no popup: VR safe). With the field empty: Favourites, Recent, In this profile, This
// cockpit (the loaded aircraft's own, with its labels) and X-Plane's tree. With words typed: one ranked list of
// X-Plane's, the cockpit's and (datarefs) every plugin's names (LookupIndex), at most 200 rows, with how many match. Each row has a star to
// keep it as a favourite (a lit square, not colour alone). A pick is remembered as recent. Favourites and recent
// are kept in smart_levers.ini ([lookup]).

#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "core/commands/Lookup.h"

namespace sl::settings {
struct Settings;
}
namespace sl::aircraft {
class Cockpit;
}

namespace sl::ui {

class NameLookup {
public:
    NameLookup(events::LookupKind kind, settings::Settings& settings, const aircraft::Cockpit& cockpit);

    // What was picked.
    struct Pick {
        std::string name;           // the command / dataref
        int         index = -1;     // an array element named in the cockpit
        int         control = -1;   // the cockpit control it was found in (index in Cockpit::Controls_cai), -1 = none
        int         ref = 0;        // which of the control's names (a knob's + = 0, - = 1)
    };
    // Draws the list for `filter` (the field's text); `current` is highlighted ("name" or "name[1]"); `inProfile`:
    // the names the profile uses; `knows`: does X-Plane know a typed full name now. True when a name was picked.
    bool ui_draw_cai(const std::string& filter, const std::string& current, const std::vector<std::string>& inProfile,
                     const std::function<bool(const std::string&)>& knows, Pick& pick);

private:
    // Builds the index again when the cockpit or X-Plane's list changed.
    void Refresh_cai();
    // One row: the star, then the label / name; true when picked.
    bool ui_row_cai(const std::string& fullName, int entry, const std::string& current, Pick& pick);
    // A group of names (Favourites, Recent, In this profile); true when one was picked.
    bool ui_names_cai(const char* title, const std::vector<std::string>& names, const std::string& current, Pick& pick);
    // Remembers `fullName` as picked last.
    void Remember_cai(const std::string& fullName);
    // Favourite on / off.
    void ToggleFavourite_cai(const std::string& fullName);
    std::vector<std::string>& Favourites_cai();
    std::vector<std::string>& Recent_cai();

    events::LookupKind       mKind;
    settings::Settings&      mSettings;
    const aircraft::Cockpit& mCockpit;
    events::LookupIndex      mIndex;
    bool                     mBuilt = false;
    bool                     mListLoaded = false;
    std::size_t              mCockpitRevision = 0;
    std::size_t              mLiveRevision = 0;
    double                   mLiveCheckAt = 0.0;
    std::string              mSearched;            // the filter mResult is for
    events::LookupIndex::Result mResult;
};

} // namespace sl::ui
